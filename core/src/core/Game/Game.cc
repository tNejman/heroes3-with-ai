#include "core/Game/Game.h"

#include <cassert>
#include <format>
#include <iostream>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include <engine/model/IGraphics/IRVisitor.h>

#include <aux/Err.hpp>
#include <aux/Overload.hpp>

#include "core/Algorithms/MinimaxAI.h"
#include "core/Battle/Battle.h"
#include "core/Battle/BattleCharacterProxy.h"
#include "core/Character/Character.h"
#include "core/Exceptions/UnknownStateException.hpp"
#include "core/Game/Context.h"
#include "core/Game/StateBattle.h"  // IWYU pragma: keep
#include "core/Game/StateOverworld.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Player/Player.h"
#include "core/Unit/Faction.hpp"
#include "core/WorldMap/WorldMap.h"

game::state::transition::StateTransition Game::handleStateIndependentCommand(
    const game::state::transition::StateIndependentCommand& command ) noexcept {
  return std::visit(
      Overload{ [&]( const game::state::transition::SwitchCharacter& ) -> game::state::transition::StateTransition {
        context_.nextCharacter();
        std::cout << "switching hero. Now controlling: " << context_.getCurrentCharacter().getName()
                  << ", at x=" << context_.getCurrentCharacter().getCoords().x_
                  << " y=" << context_.getCurrentCharacter().getCoords().y_
                  << std::endl;  // NOLINT(performance-avoid-endl)
        return game::state::transition::NoTransition{};
      } },
      command );
}

void Game::handleStateTransition( const game::state::transition::StateTransition& transition ) noexcept {
  std::visit( Overload{ []( const game::state::transition::NoTransition& ) {},
                        [&]( const game::state::transition::PopState& ) {
                          this->getStateStack().pop();
                          removeCharactersWithNoUnits();
                        },
                        [&]( const game::state::transition::RequestBattle& rb ) { startBattle( rb ); },
                        [&]( const game::state::transition::FinishBattle& fb ) {
                          const auto update_character = [&]( const BattleCharacterProxy& proxy ) {
                            const int character_id = proxy.getCharacter().getId();
                            auto army = proxy.army();
                            const int character_current_mana_post_battle = proxy.getCurrentMana();
                            auto character = context_.findCharacterById( character_id );
                            const int mana_spent_in_battle =
                                character->stats().getMana().max_mana_ - character_current_mana_post_battle;

                            character->replaceArmy( std::move( army ) );
                            character->stats().spendMana( mana_spent_in_battle );
                          };

                          update_character( fb.attacker_ );
                          update_character( fb.defender_ );
                          handleStateTransition( game::state::transition::PopState{} );
                        } },
              transition.transition_ );
}

void Game::removeCharactersWithNoUnits() {
  // TODO fix
  for ( const auto& player : context_.getPlayers() ) {
    for ( auto it = player->getCharacters().begin(); it != player->getCharacters().end(); ++it ) {
      bool all_empty = true;
      for ( auto& unit : ( *it )->army().getParty() ) {
        if ( unit ) {
          all_empty = false;
        }
      }
      if ( all_empty ) {
        this->getStateStack().top().applySystemCommand( game::state::transition::EraseTile{ ( *it )->getCoords() },
                                                        context_ );
        player->getCharacters().erase( it );
        break;
      }
    }
  }
}

void Game::placeCharactersOnWorldMap() noexcept {
  for ( const auto& player_ptr : context_.getPlayers() ) {
    for ( const auto& character_ptr : player_ptr->getCharacters() ) {
      this->getStateStack().top().applySystemCommand(
          game::state::transition::PlaceCharacter{ .character_id_ = character_ptr->getId(),
                                                   .destination_ = character_ptr->getCoords() },
          context_ );
    }
  }
}

void Game::startBattle( const game::state::transition::RequestBattle& request ) {
  auto attacker = context_.findCharacterById( request.attacker_id_ );
  auto defender = context_.findCharacterById( request.defender_id_ );
  if ( attacker == nullptr ) {
    err::raise<UnknownStateException>( std::format( "attacker not found; id={}", request.attacker_id_ ) );
  }
  if ( defender == nullptr ) {
    err::raise<UnknownStateException>( std::format( "defender not found; id={}", request.defender_id_ ) );
  }
  this->getStateStack().push( std::make_unique<game::StateBattle>( *attacker, *defender, request.terrain_ ) );
}

/* === @PUBLIC === */

Game::Game( std::vector<std::shared_ptr<Player>>&& players, WorldMap&& world_map ) noexcept
    : context_( std::move( players ) ), minimax_( nullptr ) {
  err::passCondOrAbort( context_.getPlayers().size() >= 2, "at least 2 players needed to play" );
  this->getStateStack().push( game::StateOverworld::createUniqueptr( std::move( world_map ) ) );
  this->placeCharactersOnWorldMap();
}

/* === COMMAND === */

[[nodiscard]] std::vector<game::state::transition::UserCommand> Game::legalCommands() const noexcept {
  return this->getStateStack().top().legalCommands();
}
void Game::applyCommand( const game::state::transition::UserCommand& command ) noexcept {
  incrementTickSinceStart();

  game::state::transition::StateTransition transition = [&]() -> game::state::transition::StateTransition {
    if ( const auto* state_indep_command =
             std::get_if<game::state::transition::StateIndependentCommand>( &command.command_ ) ) {
      return handleStateIndependentCommand( *state_indep_command );
    }
    return this->getStateStack().top().applyCommand( command, context_ );
  }();
  handleStateTransition( transition );
}
[[nodiscard]] bool Game::isLegalCommand( const game::state::transition::UserCommand& command ) const noexcept {
  return this->getStateStack().top().isLegalCommand( command );
}

/* === END COMMMAND === */

[[nodiscard]] const game::Context& Game::getContext() const noexcept {
  return context_;
}