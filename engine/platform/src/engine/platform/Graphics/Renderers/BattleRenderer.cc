#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <variant>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Vector2.hpp>

#include <engine/model/IGame/Coords.h>
#include <engine/model/IGraphics/ISpriteFactory.h>

#include "engine/platform/Graphics/GraphicsHelperFunctions.hpp"
#include "engine/platform/Graphics/GraphicsLib.h"
#include "engine/platform/Graphics/Renderers/BattleRenderer.h"
#include "engine/platform/Graphics/Renderers/IRenderer.hpp"
#include "engine/platform/Graphics/SpriteBindingDefs.h" // IWYU pragma: keep

#include <aux/Err.hpp>
#include <aux/_NotImplementedException.hpp>

#include <core/Battle/Battle.h>
#include <core/Battle/Tile.h>  // IWYU pragma: keep
#include <core/Game/StateBattle.h>
#include <core/Game/UserCommand.hpp>
#include <core/Misc/ProjectLib.h>
#include <core/Unit/UnitStack.h>
#include "engine/platform/Graphics/SpriteBindingDefs.h" // IWYU pragma: keep

[[nodiscard]] std::pair<int, int> BattleRenderer::getHexagonOffset( CoordPair coords ) noexcept {
  int offset_x = graphics::BATTLE_MAP_SPRITE_INITIAL_OFFSET_X_ODD + ( coords.x_ * graphics::BATTLE_MAP_SPRITE_X_DELTA );
  int offset_y = graphics::BATTLE_MAP_SPRITE_INITIAL_OFFSET_Y_ODD
                 + ( ( 5 - ( coords.y_ / 2 ) ) * graphics::BATTLE_MAP_SPRITE_Y_DELTA );

  if ( coords.y_ % 2 == 0 ) {
    offset_x += graphics::BATTLE_MAP_SPRITE_ADJUST_EVEN_X;
    offset_y += graphics::BATTLE_MAP_SPRITE_ADJUST_EVEN_Y;
  }
  return { offset_x, offset_y };
}

void BattleRenderer::renderBackground() noexcept {
  Terrain background = object_.get().getBattlefield()->getBackground();
  sf::Sprite background_sprite =
      // SpriteFactory::getSpriteFromBindingV( Tagged<Terrain, SpriteDomain::BATTLE>( background ) );
      SpriteFactory::make<Terrain, game::StateBattle>( background );
  target_render_texture_.get().draw( background_sprite );
}
void BattleRenderer::renderCharacters() noexcept {
  const auto attacker = object_.get().getAttacker();
  const auto defender = object_.get().getDefender();

  sf::Sprite attacker_sprite =
      // SpriteFactory::getSpriteFromBindingV( attacker->getType(), CharacterMoveDirection::DOWN_RIGHT );
      SpriteFactory::make<Character, game::StateBattle>( *attacker );  // @TODO fix to actual battle sprites
  attacker_sprite.setPosition( { 0, 0 } );
  target_render_texture_.get().draw( attacker_sprite );

  sf::Sprite defender_sprite =
      // SpriteFactory::getSpriteFromBindingV( attacker->getType(), CharacterMoveDirection::DOWN_LEFT );
      SpriteFactory::make<Character, game::StateBattle>( *attacker );  // @TODO fix to actual battle sprites
  const sf::FloatRect defender_bounds{ defender_sprite.getGlobalBounds() };
  const float target_width{ static_cast<float>( target_render_texture_.get().getSize().x ) };
  defender_sprite.move(
      { target_width - ( defender_bounds.position.x + defender_bounds.size.x ), -defender_bounds.position.y } );

  target_render_texture_.get().draw( defender_sprite );
}

void BattleRenderer::renderGrid() noexcept {
  const static sf::Texture combined_hexagons_texture = [] {
    sf::RenderTexture combined_hexagons{ sf::Vector2u{ graphics::WINDOW_WIDTH, graphics::WINDOW_HEIGHT } };
    sf::Sprite hex_sprite = SpriteFactory::make<HexagonType, game::StateBattle>( HexagonType::EMPTY );
    combined_hexagons.clear( sf::Color::Transparent );

    for ( int x = 0; x < MAP_WIDTH_BF; ++x ) {
      for ( int y = 0; y < MAP_HEIGHT_BF; ++y ) {
        auto [offset_x, offset_y] = getHexagonOffset( { x, y } );
        hex_sprite.setPosition( sf::Vector2f{ static_cast<float>( offset_x ), static_cast<float>( offset_y ) } );
        combined_hexagons.draw( hex_sprite );
      }
    }
    combined_hexagons.display();
    return combined_hexagons.getTexture();
  }();

  target_render_texture_.get().draw( sf::Sprite{ combined_hexagons_texture } );
}

void BattleRenderer::renderMoves() noexcept {
  for ( const auto& move : object_.get().getPossibleMoves() ) {
    std::pair<int, int> offset;
    sf::Sprite hex_sprite = [&] {
      err::passCondOrAbort( std::holds_alternative<game::state::transition::BattleCommand>( move.command_ ),
                            "Battle::getPossibleMoves ought to return BattleCommand wrappers only" );
      game::state::transition::BattleCommand command =
          std::get<game::state::transition::BattleCommand>( move.command_ );
      switch ( command.action_ ) {
        case game::state::transition::BattleCommand::Action::MOVE: {
          offset = getHexagonOffset( command.destination_ );
          return SpriteFactory::make<HexagonType, game::StateBattle>( HexagonType::MOVE );
          break;
        }
        case game::state::transition::BattleCommand::Action::ATTACK: {
          offset = getHexagonOffset( command.destination_ );
          return SpriteFactory::make<HexagonType, game::StateBattle>( HexagonType::ATTACK );
          break;
        }
        case game::state::transition::BattleCommand::Action::WAIT: {
          offset = getHexagonOffset( object_.get().getUnitInAction()->getCoordsInBattle() );
          return SpriteFactory::make<HexagonType, game::StateBattle>( HexagonType::IN_ACTION );
          break;
        }
        case game::state::transition::BattleCommand::Action::DEFEND: {
          err::raise<NotImplementedException>();
          break;
        }
      }
      std::unreachable();
    }();

    sf::Sprite& actual_sprite = hex_sprite;
    actual_sprite.setPosition(
        sf::Vector2f{ static_cast<float>( offset.first ), static_cast<float>( offset.second ) } );
    target_render_texture_.get().draw( actual_sprite );
  }
}
void BattleRenderer::renderObjects() noexcept {
  static constexpr int FEET_FROM_TOP_OFFSET = 40;

  static const sf::Texture health_box_tex = [] {
    sf::Texture tex;
    err::passCondOrAbort( tex.loadFromFile( "assets/sprites/battle/aux/unit_health_template.png" ) );
    return tex;
  }();
  static const sf::Font health_num_font = [] {
    sf::Font font;
    err::passCondOrAbort( font.openFromFile( "assets/fonts/DejaVuSans.ttf" ) );
    return font;
  }();

  for ( size_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( int y = MAP_HEIGHT_BF - 1; y >= 0;
          --y /* has to be int so ">= 0" is ever true; also render from top down, same as in world map */ ) {
      if ( object_.get().getBattlefield()->getGrid()[x][static_cast<size_t>( y )]->getObject() == nullptr
           || object_.get().getBattlefield()->getGrid()[x][static_cast<size_t>( y )]->getObject()->asUnit()
                  == nullptr ) {
        continue;
      }
      const UnitStack* unit = object_.get()
                                  .getBattlefield()
                                  ->getGrid()[x][static_cast<size_t>( y )]
                                  ->getObject()
                                  ->asUnit();  // @TODO cleanup readability

      sf::Sprite unit_sprite =
          // SpriteFactory::getSpriteFromBindingV( unit->getData().type_ ); // @TODO make sure this is ok
          SpriteFactory::make<UnitStack, game::StateBattle>( *unit );
      auto [tile_offset_x, tile_offset_y] = getHexagonOffset( unit->getCoordsInBattle() );
      auto unit_draw_x = static_cast<float>( tile_offset_x )
                         + ( static_cast<float>( graphics::HEXAGON_SPRITE_WIDTH ) / 2 )
                         - ( static_cast<float>( unit_sprite.getTextureRect().size.x ) / 2 );
      auto unit_draw_y =
          static_cast<float>( tile_offset_y + FEET_FROM_TOP_OFFSET - graphics::getFootHeightForUnit( *unit ) );
      unit_sprite.setPosition( sf::Vector2f{ unit_draw_x, unit_draw_y } );

      if ( object_.get().getDefender()->army().containsInParty( *unit ) ) {
        graphics::flipSpriteHorizontally( unit_sprite );
      }

      target_render_texture_.get().draw( unit_sprite );

      /* === draw health === */
      sf::Sprite health_box_sprite{ health_box_tex };
      const float health_box_draw_x = unit_draw_x + ( unit_sprite.getLocalBounds().size.x / 2 );

      health_box_sprite.setPosition( sf::Vector2f{ health_box_draw_x, unit_draw_y } );
      target_render_texture_.get().draw( health_box_sprite );

      sf::Text health_num( health_num_font, std::to_string( unit->getSize() ), 9 );
      health_num.setFillColor( sf::Color::White );

      const sf::Vector2f text_center{ health_num.getLocalBounds().getCenter() };
      health_num.setOrigin( sf::Vector2f{ std::round( text_center.x ), std::round( text_center.y ) } );

      const sf::Vector2f box_center{ health_box_sprite.getGlobalBounds().getCenter() };
      health_num.setPosition( sf::Vector2f{ std::round( box_center.x ), std::round( box_center.y ) } );

      target_render_texture_.get().draw( health_num );
    }
  }
}

BattleRenderer::BattleRenderer( sf::RenderTexture& target_render_texture, const Battle& battle ) noexcept
    : IRenderer<Battle>( target_render_texture, battle ) {
}

void BattleRenderer::render() {
  renderBackground();
  renderCharacters();
  renderGrid();
  renderMoves();
  renderObjects();
}