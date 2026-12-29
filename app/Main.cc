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
#include <chrono>
#include <cmath>
#include <memory>
#include <meta>
#include <optional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

#include "aux/Builder.hpp"
#include "aux/Err.hpp"
// #include "core/Algorithms/IAlgorithm.hpp"
// #include "core/Algorithms/MinimaxAI.h"
#include "core/Algorithms/HeavyMCTSAlgorithm.h"
#include "core/Algorithms/HeavyParallelRootMCTSAlgorithm.h"
#include "core/Algorithms/IAlgorithm.hpp"
#include "core/Algorithms/MCTSAlgorithm.h"
#include "core/Algorithms/MinimaxAI.h"
#include "core/Algorithms/ParallelRootMCTSAlgorithm.h"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"
#include "core/Game/Game.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"
#include "core/Misc/BuilderDefaults.hpp"  // IWYU pragma: keep
#include "core/Misc/ProjectLib.h"
#include "core/Player/Player.h"
#include "core/Unit/Faction.hpp"
#include "core/Unit/UnitStack.h"
#include "core/Unit/UnitsLib.h"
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
          .setIsUser( true )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 10, .defense_ = 10, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .build<std::shared_ptr>() );
  characters.push_back(
      Builder<Character>{}
          .setName( "john" )
          .setCoords( CoordPair{ 5, 5 } )
          .setIsUser( true )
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
  characters[0]->army().recruitUnitStack( UnitStack{ CastleUnitType::GRIFFIN, 10 } );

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

}  // namespace

int main() {
  preMain();

  Game game{ producePresetPlayers(), MapLoader{}.load( WORLD_MAP_INPUT_PATH ) };
  std::shared_ptr<IAlgorithm> minimax =
      Builder<MinimaxAI>{}.setDepth( static_cast<uint16_t>( 5 ) ).build<std::shared_ptr>();
  std::shared_ptr<IAlgorithm> mcts_heavy = Builder<HeavyMCTSAlgorithm>{}
                                               .setTimeLimit( std::chrono::milliseconds( 10000 ) )
                                               .setMovedByAttacker( true )
                                               .setConstAttackPriority( 0.6 )
                                               .build<std::shared_ptr>();

  std::shared_ptr<IAlgorithm> mcts_multi_thread = Builder<ParallelRootMCTSAlgorithm>{}
                                                      .setTimeLimit( std::chrono::milliseconds( 10000 ) )
                                                      .setMovedByAttacker( true )
                                                      .setThreadCount( static_cast<std::size_t>( 10 ) )
                                                      .build<std::shared_ptr>();

  std::shared_ptr<IAlgorithm> mcts_multi_thread_heavy = Builder<HeavyParallelRootMCTSAlgorithm>{}
                                                            .setTimeLimit( std::chrono::milliseconds( 5000 ) )
                                                            .setMovedByAttacker( true )
                                                            .setThreadCount( static_cast<std::size_t>( 10 ) )
                                                            .setConstAttackPriority( 0.7 )
                                                            .build<std::shared_ptr>();
  std::shared_ptr<IAlgorithm> mcts_multi_tree = Builder<ParallelTreeMCTSAlgorithm>{}
                                                    .setTimeLimit( std::chrono::milliseconds( 10000 ) )
                                                    .setMovedByAttacker( false )
                                                    .setThreadCount( static_cast<std::size_t>( 10 ) )
                                                    .setCpConstant( std::numbers::sqrt2 )
                                                    .build<std::shared_ptr>();
  std::shared_ptr<IAlgorithm> mcts_multi_tree_heavy = Builder<HeavyParallelTreeMCTSAlgorithm>{}
                                                          .setTimeLimit( std::chrono::milliseconds( 10000 ) )
                                                          .setMovedByAttacker( false )
                                                          .setThreadCount( static_cast<std::size_t>( 10 ) )
                                                          .setConstAttackPriority( 0.7 )
                                                          .setCpConstant( std::numbers::sqrt2 / 3 )
                                                          .build<std::shared_ptr>();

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

    auto* battle = game.getState().getBattle();
    if ( battle != nullptr && battle->isAIMove() ) {
      std::shared_ptr<Battle> battle_copy = battle->copy();
      game::StateBattle state_battle( *battle_copy );
      std::shared_ptr<UserCommand> user_command =
          // std::make_shared<UserCommand>( mcts_multi_thread_heavy->getBestMove( state_battle ) );
          // std::make_shared<UserCommand>( minimax->getBestMove( state_battle ) );
          // std::make_shared<UserCommand>( mcts_multi_tree->getBestMove( state_battle ) );
          std::make_shared<UserCommand>( mcts_multi_tree_heavy->getBestMove( state_battle ) );
      auto command_to_print = std::get<BattleCommand>( *user_command.get() );
      std::cout << "prediction " << command_to_print.destination << std::endl;
      game.applyCommand( command_to_print );
    }
    GameRenderer{ window, target, game }.render();
  }
};

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)