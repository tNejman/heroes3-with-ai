#include "core/Algorithms/HeavyMCTSAlgorithm.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <random>
#include <variant>
#include <vector>

#include "core/Algorithms/MCTSAlgorithm.h"
#include "core/Algorithms/RandomGenerator.hpp"
#include "core/Battle/Battle.h"
#include "core/Battle/BattleField.h"
#include "core/Battle/Tile.h"
#include "core/Character/Army.h"
#include "core/Game/StateBattle.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Unit/UnitStack.h"

namespace {

[[nodiscard]] bool moveLeadsToAttack( const game::state::transition::BattleCommand& cmd,
                                      const std::shared_ptr<BattleField>& battlefield,
                                      const character::Army::Party& enemy_party, bool active_is_ranged,
                                      bool active_is_blocked, const CoordPair& active_coords ) noexcept {
  if ( cmd.action_ != game::state::transition::BattleCommand::Action::MOVE ) {
    return false;
  }
  if ( active_is_ranged && !active_is_blocked ) {
    return cmd.destination_.x_ == active_coords.x_ && cmd.destination_.y_ == active_coords.y_;
  }

  const auto dest_tile = battlefield->getTileByProxy( cmd.destination_ );
  if ( !dest_tile ) {
    return false;
  }

  for ( const auto& neighbor_tile : battlefield->getTileNeighbours( dest_tile ) ) {
    if ( !neighbor_tile ) {
      continue;
    }
    if ( auto* obj = neighbor_tile->getObject(); obj != nullptr ) {
      if ( const UnitStack* target = obj->asUnit(); target != nullptr ) {
        if ( std::ranges::any_of( enemy_party,
                                  [target]( const auto& u ) { return u && std::addressof( *u ) == target; } ) ) {
          return !active_is_ranged;
        };
      }
    }
  }

  return active_is_ranged;
}
}  // namespace

const game::state::transition::UserCommand& HeavyMCTSAlgorithm::pickHeavyCommand(
    const Battle& battle, const std::vector<game::state::transition::UserCommand>& legal_moves ) const noexcept {
  const auto state = battle.getState();
  if ( ( state != battle::State::MOVING && state != battle::State::ATTACKING ) || legal_moves.size() <= 1 ) {
    return randomElement( legal_moves );
  }

  const UnitStack* active = battle.getUnitInAction();
  const auto battlefield = battle.getBattlefield();
  if ( active == nullptr || !battlefield ) {
    return randomElement( legal_moves );
  }

  const auto& att_party = battle.getAttacker()->army().getParty();
  const auto& def_party = battle.getDefender()->army().getParty();
  const bool active_is_att =
      std::ranges::any_of( att_party, [active]( const auto& u ) { return u && std::addressof( *u ) == active; } );
  const auto& enemy_party = active_is_att ? def_party : att_party;
  const bool active_is_ranged = active->getData().is_range_;
  const bool active_is_blocked = active_is_ranged ? battle.isUnitBlocked( *active ) : false;
  const CoordPair active_coords = active->getCoordsInBattle();

  std::vector<std::size_t> attack_indices;
  std::vector<std::size_t> other_indices;
  attack_indices.reserve( legal_moves.size() );
  other_indices.reserve( legal_moves.size() );

  for ( std::size_t i = 0; i < legal_moves.size(); ++i ) {
    const auto* bc = std::get_if<game::state::transition::BattleCommand>( &legal_moves[i].command_ );
    const bool is_attack_choice = ( bc != nullptr )
                                  && ( ( state == battle::State::ATTACKING )
                                           ? ( bc->action_ == game::state::transition::BattleCommand::Action::ATTACK )
                                           : moveLeadsToAttack( *bc, battlefield, enemy_party, active_is_ranged,
                                                                active_is_blocked, active_coords ) );
    if ( is_attack_choice ) {
      attack_indices.push_back( i );
    } else {
      other_indices.push_back( i );
    }
  }

  if ( attack_indices.empty() ) {
    return legal_moves[randomElement( other_indices )];
  }
  if ( other_indices.empty() ) {
    return legal_moves[randomElement( attack_indices )];
  }

  std::uniform_real_distribution<double> dist{ 0.0, 1.0 };
  const bool choose_attack = dist( getRng() ) < const_attack_priority_;
  return legal_moves[randomElement( choose_attack ? attack_indices : other_indices )];
}

HeavyMCTSAlgorithm::HeavyMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                                        std::size_t max_rollout_size, double const_attack_priority ) noexcept
    : MCTSAlgorithm( time_limit, moved_by_attacker, max_rollout_size ),
      const_attack_priority_( const_attack_priority ) {};

double HeavyMCTSAlgorithm::rollout( game::StateBattle& state_battle, double initial_attack_army,
                                    double initial_defender_army ) noexcept {
  std::size_t iters = 0;
  std::size_t max_rollout_size = getMaxRolloutSize();
  game::state::transition::StateTransition state_transition = game::state::transition::None{};

  while ( !std::holds_alternative<game::state::transition::PopState>( state_transition.transition_ )
          && iters++ < max_rollout_size ) {
    const auto legal_moves = state_battle.legalCommands();
    if ( legal_moves.empty() ) {
      break;
    }
    const game::state::transition::UserCommand& chosen_cmd = pickHeavyCommand( state_battle.viewBattle(), legal_moves );
    state_transition = state_battle.applyCommand( chosen_cmd, true );
  }

  return evaluateBattleState( state_battle.viewBattle(), initial_attack_army, initial_defender_army );
}