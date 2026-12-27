#include "core/Game/StateBattle.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <magic_enum/magic_enum.hpp>
#include <memory>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "aux/Err.hpp"
#include "aux/_NotImplementedException.hpp"
#include "core/Battle/Battle.h"
#include "core/Battle/BattleField.h"
#include "core/Battle/Tile.h"
#include "core/Character/Character.h"
#include "core/Game/Context.h"
#include "core/Game/IState.h"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.h"
#include "core/Misc/ProjectLib.h"
#include "engine/model/IGame/Coords.h"
#include "engine/model/IGraphics/IRVisitor.h"

[[nodiscard]] std::vector<BattleCommand> game::StateBattle::createMoveCommands( const Battle &battle_ ) noexcept {
  std::vector<BattleCommand> valid_moves;
  if ( battle_.getUnitInAction() == nullptr ) {
    return valid_moves;
  }

  CoordPair start = battle_.getUnitInAction()->getCoordsInBattle();
  auto max_steps = static_cast<uint32_t>( battle_.getUnitInAction()->getData().speed_ );

  std::queue<std::pair<std::shared_ptr<Tile>, uint32_t>> queue;
  std::set<CoordPair> visited;

  std::shared_ptr<Tile> start_tile = battle_.getBattlefield()->getTileByProxy( start );
  if ( !start_tile ) {
    return valid_moves;
  }

  queue.emplace( start_tile, 0U );
  visited.insert( start );
  while ( !queue.empty() ) {
    auto [current_tile, cost] = queue.front();
    queue.pop();

    const CoordPair current_coords = current_tile->getCoords();
    valid_moves.push_back( BattleCommand{ .action = BattleCommand::Action::MOVE, .destination = current_coords } );

    if ( cost >= max_steps ) {
      continue;
    }

    for ( const auto &neighbor_tile : battle_.getBattlefield()->getTileNeighbours( current_tile ) ) {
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

[[nodiscard]] std::vector<BattleCommand> game::StateBattle::createAttackCommands( const Battle &battle ) noexcept {
  std::vector<BattleCommand> valid_moves;
  const UnitStack *active = battle.getUnitInAction();
  if ( active == nullptr ) {
    return valid_moves;
  }

  const bool can_shoot =
      active->getData().is_range_ && !battle.isUnitBlocked( *active ) && !battle.hasUnitInActionMoved();
  if ( can_shoot ) {
    const auto &att_party = battle.getAttacker()->army().getParty();
    const auto &def_party = battle.getDefender()->army().getParty();
    const bool active_is_att =
        std::ranges::any_of( att_party, [active]( const auto &u ) { return u && &*u == active; } );
    const auto &enemy_party = active_is_att ? def_party : att_party;

    valid_moves.reserve( enemy_party.size() );
    for ( const auto &maybe_enemy : enemy_party ) {
      if ( maybe_enemy ) {
        valid_moves.push_back(
            BattleCommand{ .action = BattleCommand::Action::ATTACK, .destination = maybe_enemy->getCoordsInBattle() } );
      }
    }
    return valid_moves;
  }

  if ( auto start_tile = battle.getBattlefield()->getTileByProxy( active->getCoordsInBattle() ) ) {
    for ( const auto &neighbor_tile : battle.getBattlefield()->getTileNeighbours( start_tile ) ) {
      if ( !neighbor_tile ) {
        continue;
      }
      if ( auto *obj = neighbor_tile->getObject(); obj != nullptr ) {
        if ( const UnitStack *target = obj->asUnit(); target != nullptr && !battle.isSameArmy( *active, *target ) ) {
          valid_moves.push_back(
              BattleCommand{ .action = BattleCommand::Action::ATTACK, .destination = target->getCoordsInBattle() } );
        }
      }
    }
  }
  return valid_moves;
}

[[nodiscard]] std::vector<BattleCommand> game::StateBattle::createWaitCommands( const Battle &battle ) noexcept {
  const UnitStack *active = battle.getUnitInAction();
  if ( active == nullptr ) {
    return {};
  }
  if ( battle.getState() == battle::State::MOVING && battle.hasUnitInActionWaited() ) {
    return {};
  }
  return { BattleCommand{ .action = BattleCommand::Action::WAIT, .destination = active->getCoordsInBattle() } };
}

game::StateTransition game::StateBattle::handleMoveStack( const BattleCommand &ms ) noexcept {
  battle_.move( *battle_.getUnitInAction(), ms.destination );
  battle_.setBattleState( battle::State::ATTACKING );
  return game::NoTransition{};
}
game::StateTransition game::StateBattle::handleAttackStack( const BattleCommand &as, bool deterministic ) noexcept {
  auto *attacker = battle_.getUnitInAction();
  auto *defender = battle_.getUnitFromCoords( as.destination );
  if ( deterministic ) {
    battle_.deterministicAttack( *attacker, *defender );
  } else {
    battle_.attack( *attacker, *defender );
  }
  if ( battle_.getState() == battle::State::WIN_ATTACKER ) {
    return PopState{};  // TODO actual change
  }
  if ( battle_.getState() == battle::State::WIN_DEFENDER ) {
    return PopState{};  // TODO actual change
  }
  battle_.setBattleState( battle::State::MOVING );
  battle_.nextUnit();
  return NoTransition{};
}
game::StateTransition game::StateBattle::handleWait() noexcept {
  if ( battle_.getState() == battle::State::ATTACKING ) {
    battle_.setBattleState( battle::State::MOVING );
    battle_.nextUnit();
  } else if ( battle_.getState() == battle::State::MOVING ) {
    battle_.waitUnitInAction();
  }
  return NoTransition{};
}

// StateTransition GameStateBattle::handleDefend( const Defend & ) noexcept {
//   err::raise<NotImplementedException>();
// }

/* === @PUBLIC === */

game::StateBattle::StateBattle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender,
                                Terrain background )
    : battle_( std::move( attacker ), std::move( defender ), background ) {
}
game::StateBattle::StateBattle( Battle &battle ) : battle_( *battle.copy() ) {
}

[[nodiscard]] std::vector<UserCommand> game::StateBattle::legalCommands() const noexcept {
  // @TODO add cacheingbattle_

  std::vector<BattleCommand> legal_commands;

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

[[nodiscard]] std::vector<UserCommand> game::StateBattle::legalCommands( const Battle &battle ) const noexcept {
  // @TODO add cacheing

  std::vector<BattleCommand> legal_commands;

  switch ( battle.getState() ) {
    case battle::State::MOVING:
      legal_commands.append_range( createMoveCommands( battle ) );
      legal_commands.append_range( createWaitCommands( battle ) );
      break;
    case battle::State::ATTACKING:
      legal_commands.append_range( createAttackCommands( battle ) );
      legal_commands.append_range( createWaitCommands( battle ) );
      break;
    default:
      err::abort( "illegal to get legalCommands in state: "
                  + std::string{ magic_enum::enum_name( battle_.getState() ) } );
  }

  return { legal_commands.begin(), legal_commands.end() };
}

[[nodiscard]] game::StateTransition game::StateBattle::applyCommand( const UserCommand &command,
                                                                     game::Context & ) noexcept {
  return applyCommand( command );
}
[[nodiscard]] game::StateTransition game::StateBattle::applyCommand( const UserCommand &command ) noexcept {
  return applyCommand( command, false );
}
[[nodiscard]] game::StateTransition game::StateBattle::applyCommand( const UserCommand &command,
                                                                     bool deterministic ) noexcept {
  battle_.setPossibleMoves( this->legalCommands() );

  if ( !isLegalCommand( command ) ) {
    // TODO log what got here
    return NoTransition{};
  }
  auto battle_command = std::get<BattleCommand>( command );
  // std::cout << battle_command.destination << '\n';

  game::StateTransition transition = None{};

  switch ( battle_command.action ) {
    case BattleCommand::Action::WAIT:
      transition = handleWait();
      break;
    case BattleCommand::Action::MOVE:
      transition = handleMoveStack( battle_command );
      break;
    case BattleCommand::Action::ATTACK:
      transition = handleAttackStack( battle_command, deterministic );
      break;
    default:
      assert( false && "GameStateBattle::applyCommand -> unexpected action" );
      break;
  }
  // return std::visit( Overload{ [&]( const MoveStack &ms ) -> StateTransition { return handleMoveStack( ms ); },
  //                              [&]( const AttackStack &as ) -> StateTransition { return handleAttackStack( as ); },
  //                              [&]( const Wait &w ) -> StateTransition { return handleWait( w ); },
  //                              [&]( const Defend &d ) -> StateTransition { return handleDefend( d ); } },
  //                    std::get<BattleCommand>( command ) );
  if ( !battle_.isFinished() ) {
    battle_.setPossibleMoves( this->legalCommands() );
  }
  return transition;
}

[[nodiscard]] bool game::StateBattle::isLegalCommand( const UserCommand &command ) const noexcept {
  if ( !isCommandForThisState( command ) ) {
    return false;
  }
  return battle_.isLegalCommand( std::get<BattleCommand>( command ) );
}

void game::StateBattle::applySystemCommand( const SystemCommand &, game::Context & ) noexcept {
  err::raise<NotImplementedException>();
}

void game::StateBattle::accept( IRVisitor &v ) const noexcept {
  v.visit( *this );
}

Battle *game::StateBattle::getBattle() noexcept {
  return &battle_;
}

const Battle &game::StateBattle::viewBattle() const noexcept {
  return battle_;
}

void game::StateBattle::setBattle( Battle &battle ) noexcept {
  battle_ = std::move( *battle.copy() );
}