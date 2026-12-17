#include "engine/platform/Graphics/SpriteFactory.h"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/System/Vector2.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <magic_enum/magic_enum.hpp>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include "aux/DiscardReturn.hpp"
#include "aux/Err.hpp"
#include "aux/ToLowerString.hpp"
#include "core/Artifact/ArtifactLib.h"
#include "core/Character/Character.h"
#include "core/MapObject/MapObject.h"
#include "core/Misc/ProjectLib.h"
#include "core/Unit/UnitsLib.h"
#include "core/WorldMap/OverworldObstacle.h"

static const inline std::string SPRITE_ROOT_DIR = "assets/sprites";

[[nodiscard]] sf::Sprite SpriteFactory::cropTexture( const sf::Texture& texture, sf::Vector2<int> ltc_pos,
                                                     sf::Vector2<int> size ) noexcept {
  return sf::Sprite{ texture, sf::IntRect{ ltc_pos, size } };
}

[[nodiscard]] sf::Texture SpriteFactory::loadTextureOrAbort( std::string_view path ) noexcept {
  sf::Texture t;
  err::passCondOrAbort( t.loadFromFile( path ), "couldn't load: ", path );
  return t;
}

void SpriteFactory::eraseCharactersTextureCornerMarkers( sf::Texture& texture, unsigned int width,
                                                         unsigned int height ) noexcept {
  sf::Image image = texture.copyToImage();
  const sf::Vector2u size = image.getSize();
  for ( unsigned int y = height - 1; y < size.y; y += height ) {
    for ( unsigned int x = width - 1; x < size.x; x += width ) {
      image.setPixel( { x, y }, sf::Color::Transparent );
    }
  }
  DISCARD_RETURN() texture.loadFromImage( image );
}

void SpriteFactory::cleanupRawMagentaAndCyanTexture( sf::Texture& texture ) noexcept {
  static constexpr int MEDIUM_SHADOW_ALPHA = 64;
  static constexpr int DARK_SHADOW_ALPHA = 128;

  sf::Image image{ texture.copyToImage() };
  const sf::Vector2u size{ image.getSize() };

  for ( unsigned int y{ 0 }; y < size.y; ++y ) {
    for ( unsigned int x{ 0 }; x < size.x; ++x ) {
      const sf::Color px{ image.getPixel( { x, y } ) };

      if ( px == sf::Color{ 0, 255, 255 } ) {
        image.setPixel( { x, y }, sf::Color{ 0, 0, 0, 0 } );
      } else if ( px == sf::Color{ 255, 150, 255 } ) {
        image.setPixel( { x, y }, sf::Color{ 0, 0, 0, MEDIUM_SHADOW_ALPHA } );
      } else if ( px == sf::Color{ 255, 0, 255 } ) {
        image.setPixel( { x, y }, sf::Color{ 0, 0, 0, DARK_SHADOW_ALPHA } );
      }
    }
  }

  DISCARD_RETURN() texture.loadFromImage( image );
}

/* === @PUBLIC === */

[[nodiscard]] sf::Sprite SpriteFactory::getSpriteFromBinding( HexagonType ht ) noexcept {
  static const std::string hexagon_files_location = SPRITE_ROOT_DIR + "/battle/aux/";
  const std::string filename = hexagon_files_location + [&] -> const char* {
    switch ( ht ) {
      case HexagonType::EMPTY: return "Hexagon";
      case HexagonType::ATTACK: return "Hexagon_Attack";
      case HexagonType::MOVE: return "Hexagon_Movement";
      case HexagonType::IN_ACTION: return "Hexagon_Unit_In_Action";
    }
    err::abort( "unknown hexagon type requested to render" );
  }() + ".png";
  return sf::Sprite{ getTexture( ht, filename ) };
}

[[nodiscard]] sf::Sprite SpriteFactory::getSpriteFromBinding( artifact::Type at ) noexcept {
  static const std::string artifact_sprite_file_location = SPRITE_ROOT_DIR + "/artifacts/artifacts.png";

  static constexpr int ARTIFACT_SPRITE_WIDTH = 58;
  static constexpr int ARTIFACT_SRPITE_HEIGHT = 64;

  static constexpr int HORIZONTAL_PADDING_PRE_COLUMN_0 = 8;
  static constexpr int HORIZONTAL_PADDING_MID_COLUMNS = 5;

  static constexpr std::array<int, 6> VERTICAL_PADDING_PRE_NTH_ROW = { 6, 5, 10, 15, 8, 4 };

  auto get_sprite_location_from_sprite_relative_pos = [&]( int column, int row ) {
    err::passCondOrAbort( column >= 0 && column <= 26, "column" );
    err::passCondOrAbort( row >= 0 && row <= 5, "row" );
    int horizontal_location =
        HORIZONTAL_PADDING_PRE_COLUMN_0 + ( column * ( ARTIFACT_SPRITE_WIDTH + HORIZONTAL_PADDING_MID_COLUMNS ) );

    int vertical_location =
        std::accumulate( VERTICAL_PADDING_PRE_NTH_ROW.begin(), VERTICAL_PADDING_PRE_NTH_ROW.begin() + row + 1, 0 )
        + ( row * ARTIFACT_SRPITE_HEIGHT );

    return sf::Vector2<int>( horizontal_location, vertical_location );
  };

  auto sprite_location = [&] -> sf::Vector2<int> {
    switch ( at ) {
      case artifact::Type::CROWN_OF_THE_SUPREME_MAGI: return get_sprite_location_from_sprite_relative_pos( 17, 0 );
      case artifact::Type::HELM_OF_THE_ALABASTER_UNICORN: return get_sprite_location_from_sprite_relative_pos( 14, 0 );
      case artifact::Type::THUNDER_HELMET: return get_sprite_location_from_sprite_relative_pos( 19, 0 );
      case artifact::Type::DRAGON_WING_TABARD: return get_sprite_location_from_sprite_relative_pos( 10, 1 );
      case artifact::Type::CAPE_OF_VELOCITY: return get_sprite_location_from_sprite_relative_pos( 16, 3 );
      case artifact::Type::NECKLACE_OF_DRAGONTEETH: return get_sprite_location_from_sprite_relative_pos( 11, 1 );
      case artifact::Type::CELESTIAL_NECKLACE_OF_BLISS: return get_sprite_location_from_sprite_relative_pos( 1, 1 );
      case artifact::Type::NECKLACE_OF_SWIFTNESS: return get_sprite_location_from_sprite_relative_pos( 14, 3 );
      case artifact::Type::CENTAURS_AXE: return get_sprite_location_from_sprite_relative_pos( 2, 0 );
      case artifact::Type::TITANS_GLADIUS: return get_sprite_location_from_sprite_relative_pos( 7, 0 );
      case artifact::Type::SWORD_OF_JUDGEMENT: return get_sprite_location_from_sprite_relative_pos( 3, 1 );
      case artifact::Type::SHIELD_OF_THE_DWARVEN_LORDS: return get_sprite_location_from_sprite_relative_pos( 8, 0 );
      case artifact::Type::DRAGON_SCALE_SHIELD: return get_sprite_location_from_sprite_relative_pos( 7, 1 );
      case artifact::Type::SENTINELS_SHIELD: return get_sprite_location_from_sprite_relative_pos( 13, 0 );
      case artifact::Type::RIB_CAGE: return get_sprite_location_from_sprite_relative_pos( 21, 0 );
      case artifact::Type::DRAGON_SCALE_ARMOR: return get_sprite_location_from_sprite_relative_pos( 8, 1 );
      case artifact::Type::TITANS_CUIRASS: return get_sprite_location_from_sprite_relative_pos( 25, 0 );
      case artifact::Type::QUIET_EYE_OF_THE_DRAGON: return get_sprite_location_from_sprite_relative_pos( 5, 1 );
      case artifact::Type::EQUESTRIAN_GLOVES: return get_sprite_location_from_sprite_relative_pos( 13, 2 );
      case artifact::Type::RING_OF_VITALITY: return get_sprite_location_from_sprite_relative_pos( 11, 3 );
      case artifact::Type::RING_OF_WAYFARER: return get_sprite_location_from_sprite_relative_pos( 12, 2 );
      case artifact::Type::RING_OF_LIFE: return get_sprite_location_from_sprite_relative_pos( 12, 3 );
      case artifact::Type::DRAGONBONE_GREAVES: return get_sprite_location_from_sprite_relative_pos( 9, 1 );
      case artifact::Type::SANDALS_OF_THE_SAINT: return get_sprite_location_from_sprite_relative_pos( 0, 1 );
      case artifact::Type::BOOTS_OF_SPEED: return get_sprite_location_from_sprite_relative_pos( 15, 3 );
    }
    err::abort( "requested rendering an artifact with no preset texture" );
  }();

  return sf::Sprite{ getTexture( at, artifact_sprite_file_location ),
                     sf::IntRect{ sprite_location, { ARTIFACT_SPRITE_WIDTH, ARTIFACT_SRPITE_HEIGHT } } };
}

[[nodiscard]] sf::Sprite SpriteFactory::getSpriteFromBinding( Tagged<Terrain, SpriteDomain::WORLD> t ) noexcept {
  static const std::string file_location = SPRITE_ROOT_DIR + "/terrain/bg/";
  const std::string tex_filename = file_location + [&] -> const char* {
    switch ( t.val_ ) {
      case Terrain::GRASS: return "tgrb000";
      case Terrain::DIRT: return "tdtb000";
      case Terrain::MOSTLY_GRASS: return "tgrb022";
      case Terrain::ROCKS: return "trob000";
      case Terrain::ROCKS_CRUSHED: return "trob024";
      case Terrain::SAND: return "tsub000";
    }
    err::abort( "unknown terrain type requested to render" );
  }() + ".png";
  err::passCondOrAbort( getTexture<Terrain, SpriteDomain::WORLD>( t.val_, tex_filename ).getSize()
                        == sf::Vector2u{ 32, 32 } );
  return sf::Sprite{ getTexture<Terrain, SpriteDomain::WORLD>( t.val_, tex_filename ) };
}

[[nodiscard]] sf::Sprite SpriteFactory::getSpriteFromBinding( Tagged<Terrain, SpriteDomain::BATTLE> t ) noexcept {
  static const std::string file_location = SPRITE_ROOT_DIR + "/battle_backgrounds/";
  const std::string tex_filename = file_location + [&] -> const char* {
    // TODO find actual sprite names maybe
    switch ( t.val_ ) {
      case Terrain::GRASS:
      case Terrain::DIRT:
      case Terrain::MOSTLY_GRASS:
      case Terrain::ROCKS:
      case Terrain::ROCKS_CRUSHED:
      case Terrain::SAND: return "CmBkDrTr";
    }
    err::abort( "unknown terrain type requested to render" );
  }() + ".png";
  return sf::Sprite{ getTexture<Terrain, SpriteDomain::BATTLE>( t.val_, tex_filename ) };
}

[[nodiscard]] sf::Sprite SpriteFactory::getSpriteFromBinding( OverworldObstacleType obt ) noexcept {
  static const std::string file_location = SPRITE_ROOT_DIR + "/landscape/";
  const std::string tex_filename = file_location + [&] -> const char* {
    switch ( obt ) {
      case OverworldObstacleType::DRIED_TREE: return "AVLtRo06";
      case OverworldObstacleType::GREEN_TREE: return "AVLswt15";
    }
    err::abort( "unknown overworld obstacle type requested to render" );
  }() + ".png";
  return sf::Sprite{ getTexture<OverworldObstacleType>( obt, tex_filename, cleanupRawMagentaAndCyanTexture ) };
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( character::Type ct,
                                                               CharacterMoveDirection cmd ) noexcept {
  static constexpr int HERO_SPRITE_WIDTH = 96;
  static constexpr int HERO_SPRITE_HEIGHT = 64;

  static const std::string heroes_sprites_file_path = SPRITE_ROOT_DIR + "/heroes_adventure.png";
  static const sf::Texture& heroes_sprite_texture =
      getTexture<Character>( heroes_sprites_file_path, [&]( sf::Texture& tex_to_cleanup ) -> void {
        eraseCharactersTextureCornerMarkers( tex_to_cleanup, HERO_SPRITE_WIDTH, HERO_SPRITE_HEIGHT );
      } );

  enum horizontal_offset : int8_t {
    FACING_DOWN = 0,
    FACING_DOWN_RIGHT = 1,
    FACING_RIGHT = 2,
    FACING_UP_RIGHT = 3,
    FACING_UP = 4
  };

  const int horizontal_multiplier = [&] {
    switch ( cmd ) {
      // sprites are only facing right so assign mirrored versions and flip later
      // also leave duplicate branches; enum best switched in declared order
      case CharacterMoveDirection::UP_LEFT: return horizontal_offset::FACING_UP_RIGHT;
      case CharacterMoveDirection::UP: return horizontal_offset::FACING_UP;
      case CharacterMoveDirection::UP_RIGHT: return horizontal_offset::FACING_UP_RIGHT;
      case CharacterMoveDirection::RIGHT: return horizontal_offset::FACING_RIGHT;
      case CharacterMoveDirection::DOWN_RIGHT: return horizontal_offset::FACING_DOWN_RIGHT;
      case CharacterMoveDirection::DOWN: return horizontal_offset::FACING_DOWN;
      case CharacterMoveDirection::DOWN_LEFT: return horizontal_offset::FACING_DOWN_RIGHT;
      case CharacterMoveDirection::LEFT: return horizontal_offset::FACING_RIGHT;
    }
    err::abort( "unknown CharacerMoveDirection type requested to render" );
  }();
  const int vertical_multiplier = [&] {
    switch ( ct ) {
      case character::Type::FIRE_HERO: return 16;
      case character::Type::BLACK_HERO_WHITE_HORSE: return 9;
    }
    err::abort( "requested rendering an unknown character::Type" );
  }();

  sf::Vector2<int> sprite_local_position{ HERO_SPRITE_WIDTH * horizontal_multiplier,
                                          HERO_SPRITE_HEIGHT * vertical_multiplier };
  sf::Vector2<int> sprite_crop_size{ HERO_SPRITE_WIDTH, HERO_SPRITE_HEIGHT };

  sf::Sprite cropped_sprite = cropTexture( heroes_sprite_texture, sprite_local_position, sprite_crop_size );
  switch ( cmd ) {
    case CharacterMoveDirection::UP_LEFT:
    case CharacterMoveDirection::LEFT:
    case CharacterMoveDirection::DOWN_LEFT: flipSpriteHorizontally( cropped_sprite );
    default: break;  // other directions have dedicated textures
  }
  sf::Sprite s2 = cropped_sprite;

  return cropped_sprite;
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( CastleUnitType cut ) noexcept {
  static const std::string file_location = SPRITE_ROOT_DIR + "/units/castle/";
  const std::string tex_filename = file_location + toLower( magic_enum::enum_name( cut ) ) + ".png";

  auto crop = [cut] -> sf::Vector2<int> {
    switch ( cut ) {
      // TODO update widths to center the sprites
      case CastleUnitType::PIKEMAN: return { 62, 113 };
      case CastleUnitType::ARCHER: return { 70, 106 };  // x=115 for perfect swapping
      case CastleUnitType::GRIFFIN: return { 225, 134 };
      case CastleUnitType::SWORDSMAN: return { 50, 130 };
      case CastleUnitType::MONK: return { 74, 113 };
      case CastleUnitType::CAVALIER: return { 165, 153 };
      case CastleUnitType::ANGEL: return { 108, 108 };  // x=153 for perfect swapping sprites without offset
    }
    err::abort( "unknown Castle Unit type requested to render" );
  }();

  return sf::Sprite{ getTexture( cut, tex_filename ), sf::IntRect{ { 0, 0 }, crop } };
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( RampartUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( TowerUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( InfernoUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( NecropolisUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( DungeonUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( StrongholdUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( FortressUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( ConfluxUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory ::getSpriteFromBinding( ForgeUnitType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

[[nodiscard]] sf::Sprite SpriteFactory::getSpriteFromBinding( WarMachineType ) noexcept {
  err::passCondOrAbort( false, "not implemented" );
  std::unreachable();
}

/* === @PUBLIC === */

void SpriteFactory::flipSpriteHorizontally( sf::Sprite& sprite ) noexcept {
  const float left_before = sprite.getGlobalBounds().position.x;
  sprite.scale( sf::Vector2f{ -1.F, 1.F } );
  const float left_after = sprite.getGlobalBounds().position.x;
  sprite.move( sf::Vector2f{ left_before - left_after, 0.F } );
}

[[nodiscard]] int SpriteFactory::getFootHeightForUnit( UnitTypeV type ) noexcept {
  return std::visit(
      [&]( const auto t ) {
        using T = std::decay_t<decltype( t )>;
        static std::array<std::optional<int>, magic_enum::enum_count<T>()> heights;
        auto index = static_cast<size_t>( t );
        if ( !heights[index].has_value() ) {
          heights[index] = [&] {
            const sf::Sprite s = SpriteFactory::getSpriteFromBinding( t );
            const sf::Texture& tex = s.getTexture();
            sf::IntRect rect = s.getTextureRect();

            sf::Image image = tex.copyToImage();

            for ( int y = rect.size.y - 1; y >= 0; --y ) {
              auto abs_y = static_cast<unsigned int>( rect.position.y + y );

              for ( int x = 0; x < rect.size.x; ++x ) {
                auto abs_x = static_cast<unsigned int>( rect.position.x + x );

                sf::Color pixel = image.getPixel( { abs_x, abs_y } );

                if ( pixel.a > 0 ) {
                  return y;
                }
              }
            }
            err::passCondOrAbort( false, "transparent image" );
            std::unreachable();
          }();
        }
        return *heights[index];
      },
      type );
}