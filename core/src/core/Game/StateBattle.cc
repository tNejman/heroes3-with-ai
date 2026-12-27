#include "core/Game/StateBattle.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <magic_enum/magic_enum.hpp>

#include <engine/model/IGame/Coords.h>
#include <engine/model/IGraphics/IRVisitor.h>

#include <aux/Err.hpp>
#include <aux/_NotImplementedException.hpp>

#include "core/Battle/Battle.h"
#include "core/Battle/BattleField.h"
#include "core/Battle/TileObject.hpp"
#include "core/Character/Character.h"
#include "core/Game/Context.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"

[[nodiscard]] std::vector<game::state::transition::BattleCommand> game::StateBattle::createMoveCommands(
    const Battle& battle ) noexcept {
  err::passCondOrAbort( battle.getUnitInAction() != nullptr );
  using StepCount = unsigned int;

  std::vector<state::transition::BattleCommand> valid_moves;
  const auto max_steps = static_cast<StepCount>( battle.getUnitInAction()->getData().speed_ );
  const BattleField& battlefield = battle.getBattlefield();
  const CoordPair start = battle.getUnitInAction()->getCoordsInBattle();
  std::queue<std::pair<CoordPair, StepCount>> queue;
  std::set<CoordPair> visited;
  queue.emplace( start, 0U );
  visited.insert( start );

  while ( !queue.empty() ) {
    const auto [current_coords, cost] = queue.front();
    queue.pop();

    if ( cost > 0 ) {
      valid_moves.push_back( game::state::transition::BattleCommand{
          .action_ = state::transition::BattleCommand::Action::MOVE, .destination_ = current_coords } );
    }

    if ( cost >= max_steps ) {
      continue;
    }

    for ( const CoordPair neighbour : BattleField::getCoordPairs( current_coords ) ) {
      if ( battlefield.getObjectOnGrid( neighbour ) != nullptr || !visited.insert( neighbour ).second ) {
        continue;
      }
      queue.emplace( neighbour, cost + 1 );
    }
  }

  return valid_moves;
}

[[nodiscard]] std::vector<game::state::transition::BattleCommand> game::StateBattle::createAttackCommands(
    const Battle& battle ) noexcept {
  err::passCondOrAbort( battle.getUnitInAction() != nullptr );

  std::vector<state::transition::BattleCommand> valid_moves;
  const UnitStack& attacker = *battle.getUnitInAction();
  const BattleField& battlefield = battle.getBattlefield();

  const auto add_if_enemy = [&]( CoordPair coords ) {
    const TileObject* object = battlefield.getObjectOnGrid( coords );
    const UnitStack* target = object != nullptr ? object->asUnit() : nullptr;
    if ( target != nullptr && !battle.isSameArmy( attacker, *target ) ) {
      valid_moves.push_back( game::state::transition::BattleCommand{
          .action_ = state::transition::BattleCommand::Action::ATTACK, .destination_ = coords } );
    }
  };

  if ( !attacker.getData().is_range_ ) {
    std::ranges::for_each( BattleField::getCoordPairs( attacker.getCoordsInBattle() ), add_if_enemy );
    return valid_moves;
  }

  for ( size_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( size_t y = 0; y < MAP_HEIGHT_BF; ++y ) {
      add_if_enemy( CoordPair{ x, y } );
    }
  }
  return valid_moves;
}

[[nodiscard]] std::vector<game::state::transition::BattleCommand> game::StateBattle::createWaitCommands(
    const Battle& battle ) noexcept {
  return { game::state::transition::BattleCommand{ .action_ = game::state::transition::BattleCommand::Action::WAIT,
                                                   .destination_ = battle.getUnitInAction()->getCoordsInBattle() } };
}

game::state::transition::StateTransition game::StateBattle::handleMoveStack(
    const state::transition::BattleCommand& ms ) noexcept {
  battle_.move( *battle_.getUnitInAction(), ms.destination_ );
  battle_.setBattleState( battle::State::ATTACKING );
  return game::state::transition::NoTransition{};
}

game::state::transition::StateTransition game::StateBattle::handleAttackStack(
    const state::transition::BattleCommand& as ) noexcept {
  auto* attacker = battle_.getUnitInAction();
  auto* defender = battle_.getUnitFromCoords( as.destination_ );
  battle_.attack( *attacker, *defender );

  if ( battle_.getState() == battle::State::WIN_ATTACKER ) {
    return game::state::transition::PopState{};  // TODO actual change
  }
  if ( battle_.getState() == battle::State::WIN_DEFENDER ) {
    return game::state::transition::PopState{};  // TODO actual change
  }
  battle_.nextUnit();
  return game::state::transition::NoTransition{};
}

game::state::transition::StateTransition game::StateBattle::handleWait() noexcept {
  if ( battle_.getState() == battle::State::ATTACKING ) {
    battle_.setBattleState( battle::State::MOVING );
    battle_.nextUnit();
  } else if ( battle_.getState() == battle::State::MOVING ) {
    battle_.setBattleState( battle::State::ATTACKING );
  }
  return game::state::transition::NoTransition{};
}
// StateTransition GameStateBattle::handleDefend( const Defend & ) noexcept {
//   err::raise<NotImplementedException>();
// }

/* === @PUBLIC === */

[[nodiscard]] game::StateBattle::StateBattle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender,
                                              Terrain background ) noexcept
    : battle_( std::move( attacker ), std::move( defender ), background ) {
}
[[nodiscard]] game::StateBattle::StateBattle( Battle& battle ) noexcept : battle_( *battle.copy() ) {
}

[[nodiscard]] bool game::StateBattle::isCommandForThisState(
    const state::transition::UserCommand& command ) const noexcept {
  return std::holds_alternative<state::transition::BattleCommand>( command.command_ );
}

[[nodiscard]] bool game::StateBattle::isCommandForThisState(
    const state::transition::SystemCommand& command ) const noexcept {
  return std::holds_alternative<state::transition::BattleSystemCommand>( command.command_ );
}

[[nodiscard]] std::vector<game::state::transition::UserCommand> game::StateBattle::legalCommands() const noexcept {
  // @TODO add cacheingbattle_

  std::vector<state::transition::BattleCommand> legal_commands;

  switch ( battle_.getState() ) {
    case battle::State::MOVING:
      legal_commands.append_range( createMoveCommands( battle_ ) );
      legal_commands.append_range( createWaitCommands( battle_ ) );
      break;
    case battle::State::ATTACKING:
      legal_commands.append_range( createAttackCommands( battle_ ) );
      legal_commands.append_range( createWaitCommands( battle_ ) );
      break;
    default:
      err::abort( "illegal to get legalCommands in state: "
                  + std::string{ magic_enum::enum_name( battle_.getState() ) } );
  }

  return { legal_commands.begin(), legal_commands.end() };
}

[[nodiscard]] bool game::StateBattle::isLegalCommand( const state::transition::UserCommand& command ) const noexcept {
  if ( !isCommandForThisState( command ) ) {
    return false;
  }
  return battle_.isLegalCommand( std::get<state::transition::BattleCommand>( command.command_ ) );
}

[[nodiscard]] game::state::transition::StateTransition game::StateBattle::applyCommand(
    const state::transition::UserCommand& command ) noexcept {
  battle_.setPossibleMoves( legalCommands() );

  if ( !isLegalCommand( command ) ) {
    // TODO log what got here
    return game::state::transition::NoTransition{};
  }
  auto battle_command = std::get<state::transition::BattleCommand>( command.command_ );
  std::cout << battle_command.destination_ << '\n';

  state::transition::StateTransition transition = game::state::transition::None{};

  if ( battle_command.destination_ == battle_.getUnitInAction()->getCoordsInBattle() ) {
    transition = handleWait();
  } else if ( battle_.getState() == battle::State::ATTACKING ) {
    transition = handleAttackStack( battle_command );
  } else if ( battle_.getState() == battle::State::MOVING ) {
    transition = handleMoveStack( battle_command );
  } else {
    assert( false && "GameStateBattle::applyCommand -> unexpected state" );
  }
  // return std::visit( Overload{ [&]( const MoveStack &ms ) -> StateTransition { return handleMoveStack( ms ); },
  //                              [&]( const AttackStack &as ) -> StateTransition { return handleAttackStack( as ); },
  //                              [&]( const Wait &w ) -> StateTransition { return handleWait( w ); },
  //                              [&]( const Defend &d ) -> StateTransition { return handleDefend( d ); } },
  //                    std::get<BattleCommand>( command ) );
  if ( !battle_.isFinished() ) {
    battle_.setPossibleMoves( legalCommands() );
  }
  return transition;
}

[[nodiscard]] game::state::transition::StateTransition game::StateBattle::applyCommand(
    const state::transition::UserCommand& command, Context& /*unused*/ ) noexcept {
  return applyCommand( command );
}

void game::StateBattle::applySystemCommand( const state::transition::SystemCommand& /*unused*/,
                                            Context& /*unused*/ ) noexcept {
  err::raise<NotImplementedException>();
}

Battle* game::StateBattle::getBattle() noexcept {
  return &battle_;
}

void game::StateBattle::accept( IRVisitor& visitor ) const noexcept {
  visitor.visit( *this );
}

const Battle& game::StateBattle::viewBattle() const noexcept {
  return battle_;
}
