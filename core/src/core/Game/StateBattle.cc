#include "core/Game/StateBattle.h"

#include <cassert>
#include <iostream>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "aux/Err.hpp"
#include "aux/_NotImplementedException.hpp"
#include "core/Battle/Battle.h"
#include "core/Battle/Moves/Move.hpp"
#include "core/Battle/Moves/MoveFactory.h"
#include "core/Character/Character.h"
#include "core/Game/Context.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "engine/Graphics/IRVisitor.h"
#include "engine/IGame/Coords.h"
#include "engine/IGame/IState.h"

game::state::transition::StateTransition game::StateBattle::handleMoveStack(
    const game::state::transition::BattleCommand &ms ) noexcept {
  battle_.move( *battle_.getUnitInAction(), ms.destination );
  battle_.setBattleState( BattleState::ATTACKING );
  return game::state::transition::NoTransition{};
}
game::state::transition::StateTransition game::StateBattle::handleAttackStack(
    const game::state::transition::BattleCommand &as ) noexcept {
  auto *attacker = battle_.getUnitInAction();
  auto *defender = battle_.getUnitFromCoords( as.destination );
  battle_.attack( *attacker, *defender );

  if ( battle_.getBattleState() == BattleState::WIN_ATTACKER ) {
    return game::state::transition::PopState{};  // TODO actual change
  }
  if ( battle_.getBattleState() == BattleState::WIN_DEFENDER ) {
    return game::state::transition::PopState{};  // TODO actual change
  }
  battle_.nextUnit();
  return game::state::transition::NoTransition{};
}
game::state::transition::StateTransition game::StateBattle::handleWait() noexcept {
  if ( battle_.getBattleState() == BattleState::ATTACKING ) {
    battle_.setBattleState( BattleState::MOVING );
    battle_.nextUnit();
  } else if ( battle_.getBattleState() == BattleState::MOVING ) {
    battle_.setBattleState( BattleState::ATTACKING );
  }
  return game::state::transition::NoTransition{};
}
// StateTransition GameStateBattle::handleDefend( const Defend & ) noexcept {
//   err::raise<NotImplementedException>();
// }

/* === @PUBLIC === */

game::StateBattle::StateBattle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender,
                                Terrain background )
    : battle_( std::move( attacker ), std::move( defender ), background ) {
}

[[nodiscard]] bool game::StateBattle::isCommandForThisState(
    const state::transition::UserCommand &command ) const noexcept {
  return std::holds_alternative<state::transition::BattleCommand>( command.command_ );
}
[[nodiscard]] bool game::StateBattle::isCommandForThisState(
    const state::transition::SystemCommand &command ) const noexcept {
  return std::holds_alternative<state::transition::BattleSystemCommand>( command.command_ );
}

[[nodiscard]] std::vector<game::state::transition::UserCommand> game::StateBattle::legalCommands() const noexcept {
  err::raise<NotImplementedException>();
}

[[nodiscard]] game::state::transition::StateTransition game::StateBattle::applyCommand(
    const state::transition::UserCommand &command, [[maybe_unused]] game::Context & /*unused*/ ) noexcept {
  MoveFactory::generateMoves( battle_ );  // updates graphics

  if ( !isLegalCommand( command ) ) {
    // TODO log what got here
    return game::state::transition::NoTransition{};
  }
  auto battle_command = std::get<state::transition::BattleCommand>( command.command_ );
  std::cout << battle_command.destination << '\n';
  if ( battle_command.destination == battle_.getUnitInAction()->getCoordsInBattle() ) {
    return handleWait();
  }
  if ( battle_.getBattleState() == BattleState::ATTACKING ) {
    return handleAttackStack( battle_command );
  }
  if ( battle_.getBattleState() == BattleState::MOVING ) {
    return handleMoveStack( battle_command );
  }
  assert( false && "GameStateBattle::applyCommand -> unexpected state" );
  // return std::visit( Overload{ [&]( const MoveStack &ms ) -> StateTransition { return handleMoveStack( ms ); },
  //                              [&]( const AttackStack &as ) -> StateTransition { return handleAttackStack( as ); },
  //                              [&]( const Wait &w ) -> StateTransition { return handleWait( w ); },
  //                              [&]( const Defend &d ) -> StateTransition { return handleDefend( d ); } },
  //                    std::get<BattleCommand>( command ) );
}
[[nodiscard]] bool game::StateBattle::isLegalCommand( const state::transition::UserCommand &command ) const noexcept {
  if ( !isCommandForThisState( command ) ) {
    return false;
  }
  return battle_.isLegalCommand( std::get<state::transition::BattleCommand>( command.command_ ) );
}

void game::StateBattle::applySystemCommand( const state::transition::SystemCommand & /*unused*/,
                                            game::Context & /*unused*/ ) noexcept {
  err::raise<NotImplementedException>();
}

void game::StateBattle::accept( IRVisitor &v ) const noexcept {
  v.visit( *this );
}

const Battle &game::StateBattle::viewBattle() const noexcept {
  return battle_;
}