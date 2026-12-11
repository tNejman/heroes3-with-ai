#include <FastNoiseLite.h>
#include <engine/model/IGame/Coords.h>
#include <engine/platform/Graphics/GraphicsLib.h>
#include <engine/platform/Graphics/Renderers/GameRenderer.h>
#include <engine/platform/Input/InputHandler.h>

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/Window.hpp>
#include <SFML/Window/WindowEnums.hpp>
#include <engine/model/IGraphics/Widgets/ISlider.hpp>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "aux/Err.hpp"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"
#include "core/Game/Game.h"
#include "core/Game/UserCommand.h"
#include "core/Misc/BuilderDefaults.hpp"  // IWYU pragma: keep
#include "core/Misc/ProjectLib.h"
#include "core/Player/Player.h"
#include "core/Unit/Faction.hpp"
#include "core/Unit/UnitStack.h"
#include "core/Unit/UnitsLib.h"
#include "engine/model/IGraphics/Widgets/ISlider.hpp"
#include "engine/platform/Graphics/SpriteFactory.h"
#include "engine/platform/LoadAndSaveTools/MapLoader.h"

constexpr inline int FRAMES_PER_SECOND = 30;

constexpr inline std::string WINDOW_NAME = "Heroes3App";

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

namespace {

void preMain() {
}

std::vector<std::shared_ptr<Player>> producePresetPlayers() noexcept {
  std::vector<std::shared_ptr<Character>> characters;
  characters.push_back(
      Builder<Character>{}
          .setName( "fire_hero_down_right" )
          .setCoords( CoordPair{ 0, 0 } )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 10, .defense_ = 10, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .build<std::shared_ptr>() );
  characters.push_back(
      Builder<Character>{}
          .setName( "john" )
          .setCoords( CoordPair{ 5, 5 } )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 5, .defense_ = 5, .power_ = 5, .knowledge_ = 5 },
              character::Stats::Misc{ .morale_ = 1, .luck_ = 1 } } )
          .build<std::shared_ptr>() );

  // characters.push_back(
  //     Builder<Character>{}
  //         .setName( "john" )
  //         .setCoords( CoordPair{ 5, 5 } )
  //         .setStats( character::Stats{
  //             character::Stats::PrimarySkills{ .attack_ = 5, .defense_ = 5, .power_ = 5, .knowledge_ = 5 },
  //             character::Stats::Misc{ .morale_ = 1, .luck_ = 1 } } )
  //         .build<std::shared_ptr>() );

  characters[0]->army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 10 } );
  characters[0]->army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 15 } );
  characters[0]->army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 10 } );

  std::vector<std::shared_ptr<Character>> characters_2;
  characters_2.push_back(
      Builder<Character>{}
          .setName( "black_hero_white_horse_down_right" )
          .setCoords( CoordPair{ 2, 2 } )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 10, .defense_ = 10, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .setIsUser( false )
          .build<std::shared_ptr>() );
  characters_2.push_back(
      Builder<Character>{}
          .setName( "black_hero_white_horse_down_right" )
          .setCoords( CoordPair{ 12, 12 } )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 12, .defense_ = 15, .power_ = 8, .knowledge_ = 2 },
              character::Stats::Misc{ .morale_ = 5, .luck_ = -2 } } )
          .setIsUser( false )
          .build<std::shared_ptr>() );

  characters_2[0]->army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 5 } );
  characters_2[0]->army().recruitUnitStack( UnitStack{ CastleUnitType::ARCHER, 10 } );

  characters_2[1]->army().recruitUnitStack( UnitStack{ CastleUnitType::MONK, 5 } );
  characters_2[1]->army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 5 } );

  std::vector<std::shared_ptr<Player>> players;
  players.push_back( std::make_shared<Player>( std::move( characters ) ) );
  players.push_back( std::make_shared<Player>( std::move( characters_2 ) ) );

  return players;
}

// void generateNoise() {
//   FastNoiseLite noise{ 1337 };                                  // seed
//   noise.SetNoiseType( FastNoiseLite::NoiseType_OpenSimplex2 );  // or NoiseType_OpenSimplex2S (smoother, slower)
//   noise.SetFractalType( FastNoiseLite::FractalType_FBm );       // turns on fBm
//   noise.SetFrequency( 0.005f );                                 // feature size: lower = bigger hills (default 0.01)
//   noise.SetFractalOctaves( 6 );                                 // detail layers (default 3)
//   noise.SetFractalLacunarity( 2.0f );                           // frequency multiplier per layer (default 2.0)
//   noise.SetFractalGain( 0.5f );                                 // amplitude multiplier per layer (default 0.5)
//   float value = noise.GetNoise( x, y );  // returns roughly -1..1; same x, y, seed always gives the same value
// }

}  // namespace

int main() {
  preMain();

  Game game{ producePresetPlayers(), MapLoader{}.load( WORLD_MAP_INPUT_PATH ) };

  int window_scale_mult = 3;
  sf::RenderWindow window{
      sf::VideoMode{ sf::Vector2u{ static_cast<unsigned int>( graphics::WINDOW_WIDTH * window_scale_mult ),
                                   static_cast<unsigned int>( graphics::WINDOW_HEIGHT * window_scale_mult ) } },
      WINDOW_NAME, sf::Style::Titlebar | sf::Style::Close };
  window.setFramerateLimit( FRAMES_PER_SECOND );
  window.setPosition( sf::Vector2i{ 0, 0 } );

  sf::RenderTexture target;
  err::passCondOrAbort( target.resize( sf::Vector2u{ static_cast<unsigned int>( graphics::WINDOW_WIDTH ),
                                                     static_cast<unsigned int>( graphics::WINDOW_HEIGHT ) } ) );
  target.setSmooth( false );

  while ( window.isOpen() ) {
    if ( window.getSize()
         != sf::Vector2u( static_cast<unsigned int>( graphics::WINDOW_WIDTH * window_scale_mult ),
                          static_cast<unsigned int>( graphics::WINDOW_HEIGHT * window_scale_mult ) ) ) {
      window.setSize( { static_cast<unsigned int>( graphics::WINDOW_WIDTH * window_scale_mult ),
                        static_cast<unsigned int>( graphics::WINDOW_HEIGHT * window_scale_mult ) } );
      window.setView( sf::View{ sf::FloatRect{ { 0.F, 0.F }, sf::Vector2f{ window.getSize() } } } );
    }

    UserCommand command = None{};

    while ( std::optional event = window.pollEvent() ) {
      if ( event->is<sf::Event::Closed>() ) {
        window.close();
        return 0;
      }
      if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Q ) ) {
        command = SwitchCharacter{};
      } else if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Num1 ) ) {
        window_scale_mult = 1;
      } else if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Num2 ) ) {
        window_scale_mult = 2;
      } else if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Num3 ) ) {
        window_scale_mult = 3;
      } else if ( sf::Keyboard::isKeyPressed( sf::Keyboard::Key::Escape ) ) {
        return 0;
      } else {
        command = InputHandler::processInput( *event, game, window_scale_mult );
      }
    }
    game.applyCommand( command );
    GameRenderer{ window, target, game }.render();
    // for ( const auto& sprite : SpriteFactory::getSpriteFromBinding( slider ) ) {
    //   window.draw( sprite );
    // }
    // window.display();
  }
};

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)