#include "core/Game/StateBattle.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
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
#include "core/Battle/Tile.h"
#include "core/Character/Character.h"
#include "core/Game/Context.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"

[[nodiscard]] std::vector<game::state::transition::BattleCommand> game::StateBattle::createMoveCommands(
    const Battle& battle ) noexcept {
  std::vector<state::transition::BattleCommand> valid_moves;
  if ( battle.getUnitInAction() == nullptr ) {
    return valid_moves;
  }

  CoordPair start = battle.getUnitInAction()->getCoordsInBattle();
  auto max_steps = static_cast<uint32_t>( battle.getUnitInAction()->getData().speed_ );

  std::queue<std::pair<std::shared_ptr<Tile>, uint32_t>> queue;
  std::set<CoordPair> visited;

  std::shared_ptr<Tile> start_tile = battle.getBattlefield()->getTileByProxy( start );
  if ( !start_tile ) {
    return valid_moves;
  }

  queue.emplace( start_tile, 0U );
  visited.insert( start );
  while ( !queue.empty() ) {
    auto [current_tile, cost] = queue.front();
    queue.pop();

    const CoordPair current_coords = current_tile->getCoords();
    valid_moves.push_back( game::state::transition::BattleCommand{
        .action_ = game::state::transition::BattleCommand::Action::MOVE, .destination_ = current_coords } );

    if ( cost >= max_steps ) {
      continue;
    }

    for ( const auto& neighbor_tile : battle.getBattlefield()->getTileNeighbours( current_tile ) ) {
      if ( !neighbor_tile ) {
        continue;
      }

      CoordPair neighbour_coords = neighbor_tile->getCoords();
      // if (visited.count(neighbour_coords)) continue;
      if ( auto it = visited.find( neighbour_coords ); it != visited.end() ) {
        continue;
      }
      if ( neighbor_tile->getObject() != nullptr ) {
        continue;
      }

      queue.emplace( neighbor_tile, cost + 1 );
      visited.insert( neighbour_coords );
    }
  }
  return valid_moves;
}

[[nodiscard]] std::vector<game::state::transition::BattleCommand> game::StateBattle::createAttackCommands(
    const Battle& battle ) noexcept {
  std::vector<game::state::transition::BattleCommand> valid_moves;
  const UnitStack* active = battle.getUnitInAction();
  if ( active == nullptr ) {
    return valid_moves;
  }
  const bool can_shoot =
      active->getData().is_range_ && !battle.isUnitBlocked( *active ) && !battle.hasUnitInActionMoved();
  if ( can_shoot ) {
    const auto& att_party = battle.getAttacker()->army().getParty();
    const auto& def_party = battle.getDefender()->army().getParty();
    const bool active_is_att =
        std::ranges::any_of( att_party, [active]( const auto& u ) { return u && &*u == active; } );
    const auto& enemy_party = active_is_att ? def_party : att_party;

    valid_moves.reserve( enemy_party.size() );
    for ( const auto& maybe_enemy : enemy_party ) {
      if ( maybe_enemy ) {
        valid_moves.push_back(
            game::state::transition::BattleCommand{ .action_ = game::state::transition::BattleCommand::Action::ATTACK,
                                                    .destination_ = maybe_enemy->getCoordsInBattle() } );
      }
    }
    return valid_moves;
  }

  if ( auto start_tile = battle.getBattlefield()->getTileByProxy( active->getCoordsInBattle() ) ) {
    for ( const auto& neighbor_tile : battle.getBattlefield()->getTileNeighbours( start_tile ) ) {
      if ( !neighbor_tile ) {
        continue;
      }
      if ( auto* obj = neighbor_tile->getObject(); obj != nullptr ) {
        if ( const UnitStack* target = obj->asUnit(); target != nullptr && !battle.isSameArmy( *active, *target ) ) {
          valid_moves.push_back(
              state::transition::BattleCommand{ .action_ = state::transition::BattleCommand::Action::ATTACK,
                                                .destination_ = target->getCoordsInBattle() } );
        }
      }
    }
  }
  return valid_moves;
}

[[nodiscard]] std::vector<game::state::transition::BattleCommand> game::StateBattle::createWaitCommands(
    const Battle& battle ) noexcept {
  const UnitStack* active = battle.getUnitInAction();
  if ( active == nullptr ) {
    return {};
  }
  if ( battle.getState() == battle::State::MOVING && battle.hasUnitInActionWaited() ) {
    return {};
  }
  return { game::state::transition::BattleCommand{ .action_ = game::state::transition::BattleCommand::Action::WAIT,
                                                   .destination_ = active->getCoordsInBattle() } };
}

game::state::transition::StateTransition game::StateBattle::handleMoveStack(
    const state::transition::BattleCommand& ms ) noexcept {
  battle_.move( *battle_.getUnitInAction(), ms.destination_ );
  battle_.setBattleState( battle::State::ATTACKING );
  return game::state::transition::NoTransition{};
}
game::state::transition::StateTransition game::StateBattle::handleAttackStack(
    const game::state::transition::BattleCommand& as, bool deterministic ) noexcept {
  auto* attacker = battle_.getUnitInAction();
  auto* defender = battle_.getUnitFromCoords( as.destination_ );
  if ( deterministic ) {
    battle_.deterministicAttack( *attacker, *defender );
  } else {
    battle_.attack( *attacker, *defender );
  }
  if ( battle_.getState() == battle::State::WIN_ATTACKER ) {
    return game::state::transition::PopState{};  // TODO actual change
  }
  if ( battle_.getState() == battle::State::WIN_DEFENDER ) {
    return game::state::transition::PopState{};  // TODO actual change
  }
  battle_.setBattleState( battle::State::MOVING );
  battle_.nextUnit();
  return game::state::transition::NoTransition{};
}

game::state::transition::StateTransition game::StateBattle::handleWait() noexcept {
  if ( battle_.getState() == battle::State::ATTACKING ) {
    battle_.setBattleState( battle::State::MOVING );
    battle_.nextUnit();
  } else if ( battle_.getState() == battle::State::MOVING ) {
    battle_.waitUnitInAction();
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
    const game::state::transition::UserCommand& command, game::Context& ) noexcept {
  return applyCommand( command );
}
[[nodiscard]] game::state::transition::StateTransition game::StateBattle::applyCommand(
    const game::state::transition::UserCommand& command ) noexcept {
  return applyCommand( command, false );
}
[[nodiscard]] game::state::transition::StateTransition game::StateBattle::applyCommand(
    const game::state::transition::UserCommand& command, bool deterministic ) noexcept {
  battle_.setPossibleMoves( this->legalCommands() );

  if ( !isLegalCommand( command ) ) {
    // TODO log what got here
    return game::state::transition::NoTransition{};
  }
  auto battle_command = std::get<state::transition::BattleCommand>( command.command_ );
  // std::cout << battle_command.destination << '\n';

  state::transition::StateTransition transition = game::state::transition::None{};

  switch ( battle_command.action_ ) {
    case state::transition::BattleCommand::Action::WAIT: transition = handleWait(); break;
    case state::transition::BattleCommand::Action::MOVE: transition = handleMoveStack( battle_command ); break;
    case state::transition::BattleCommand::Action::ATTACK:
      transition = handleAttackStack( battle_command, deterministic );
      break;
    default: assert( false && "GameStateBattle::applyCommand -> unexpected action" ); break;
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

void game::StateBattle::setBattle( Battle& battle ) noexcept {
  battle_ = std::move( *battle.copy() );
}