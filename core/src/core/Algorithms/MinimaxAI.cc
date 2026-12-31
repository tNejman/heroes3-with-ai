#include "core/Algorithms/MinimaxAI.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include <magic_enum/magic_enum.hpp>
#include <sys/types.h>

#include <engine/model/IGame/Coords.h>

#include "core/Battle/Battle.h"
#include "core/Character/Character.h"
#include "core/Game/StateBattle.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Unit/UnitStack.h"

namespace {

constexpr double INF_SCORE = std::numeric_limits<double>::infinity();

[[nodiscard]] bool isAttackerTurn( const Battle& battle ) noexcept {
  const UnitStack* active = battle.getUnitInAction();
  if ( active == nullptr ) {
    return false;
  }
  const auto& att_party = battle.getAttacker()->army().getParty();
  return std::ranges::any_of( att_party, [active]( const auto& u ) { return u && &*u == active; } );
}

[[nodiscard]] double armyStrength( Character& ch ) noexcept {
  double total = 0.0;
  for ( auto& maybe_unit : ch.army().getParty() ) {
    if ( maybe_unit ) {
      total += maybe_unit->getEffectiveFightValue();
    }
  }
  return total;
}

[[nodiscard]] double evaluateBattle( const Battle& battle, double init_att_strength, double init_def_strength,
                                     std::uint32_t remaining_depth ) noexcept {
  constexpr double WIN_BONUS = 2.0;
  constexpr double DEPTH_TIE_BREAKER = 1e-4;

  const double total_init = init_att_strength + init_def_strength;
  const double att_strength = armyStrength( *battle.getAttacker() );
  const double def_strength = armyStrength( *battle.getDefender() );
  const double material_score = ( total_init > 0.0 ) ? ( ( att_strength - def_strength ) / total_init ) : 0.0;

  const battle::State state = battle.getState();
  if ( state == battle::State::WIN_ATTACKER ) {
    return WIN_BONUS + material_score + ( DEPTH_TIE_BREAKER * static_cast<double>( remaining_depth ) );
  }
  if ( state == battle::State::WIN_DEFENDER ) {
    return -WIN_BONUS + material_score - ( DEPTH_TIE_BREAKER * static_cast<double>( remaining_depth ) );
  }
  return material_score;
}

[[nodiscard]] double evaluateLeaf( const Battle& battle, double init_att_strength, double init_def_strength,
                                   std::uint32_t remaining_depth, MinimaxAI::SearchStats& stats ) noexcept {
  ++stats.nodes_visited_;
  ++stats.leaf_evaluations_;
  return evaluateBattle( battle, init_att_strength, init_def_strength, remaining_depth );
}

[[nodiscard]] int commandPriority( game::state::transition::BattleCommand::Action action ) noexcept {
  switch ( action ) {
    case game::state::transition::BattleCommand::Action::ATTACK: return 0;
    case game::state::transition::BattleCommand::Action::MOVE: return 1;
    case game::state::transition::BattleCommand::Action::WAIT: return 2;
    default: return 3;
  }
}

[[nodiscard]] double distanceToNearestEnemy( const Battle& battle, bool active_is_att, CoordPair coords ) noexcept {
  const auto& enemy_party =
      active_is_att ? battle.getDefender()->army().getParty() : battle.getAttacker()->army().getParty();
  double min_dist = INF_SCORE;
  for ( const auto& maybe_enemy : enemy_party ) {
    if ( maybe_enemy ) {
      const double dist = coords.distanceFrom( maybe_enemy->getCoordsInBattle() );
      min_dist = std::min( min_dist, dist );
    }
  }
  return ( min_dist < INF_SCORE ) ? min_dist : 0.0;
}

[[nodiscard]] std::vector<game::state::transition::UserCommand> prepareOrderedMoves( game::StateBattle& state ) {
  Battle* battle = state.getBattle();
  const UnitStack* active = battle->getUnitInAction();
  if ( active == nullptr ) {
    return {};
  }

  auto raw_moves = state.legalCommands();
  if ( raw_moves.empty() ) {
    return {};
  }

  const bool active_is_att = isAttackerTurn( *battle );
  const bool is_ranged = active->getData().is_range_;
  const CoordPair active_coords = active->getCoordsInBattle();

  const bool can_shoot = is_ranged && !battle->isUnitBlocked( *active ) && !battle->hasUnitInActionMoved();

  struct OrderedMove {
    game::state::transition::UserCommand command_;
    int priority_;
    double sort_key_;
  };

  std::vector<OrderedMove> ordered;
  ordered.reserve( raw_moves.size() );

  for ( auto& cmd : raw_moves ) {
    const auto* bc = std::get_if<game::state::transition::BattleCommand>( &cmd.command_ );
    if ( bc == nullptr ) {
      continue;
    }

    const int priority = commandPriority( bc->action_ );
    double sort_key = 0.0;

    if ( bc->action_ == game::state::transition::BattleCommand::Action::ATTACK ) {
      if ( UnitStack* target = battle->getUnitFromCoords( bc->destination_ ); target != nullptr ) {
        sort_key = -target->getEffectiveFightValue();
      }
    } else if ( bc->action_ == game::state::transition::BattleCommand::Action::MOVE ) {
      if ( can_shoot && bc->destination_ == active_coords ) {
        sort_key = -INF_SCORE;
      } else {
        const double dist = distanceToNearestEnemy( *battle, active_is_att, bc->destination_ );
        sort_key = is_ranged ? -dist : dist;
      }
    }

    ordered.push_back( OrderedMove{ .command_ = cmd, .priority_ = priority, .sort_key_ = sort_key } );
  }

  std::ranges::sort( ordered, []( const OrderedMove& a, const OrderedMove& b ) {
    if ( a.priority_ != b.priority_ ) {
      return a.priority_ < b.priority_;
    }
    return a.sort_key_ < b.sort_key_;
  } );

  std::vector<game::state::transition::UserCommand> result;
  result.reserve( ordered.size() );
  for ( auto& item : ordered ) {
    result.push_back( item.command_ );
  }
  return result;
}

void printMove( const game::state::transition::UserCommand& cmd ) {
  if ( const auto* bc = std::get_if<game::state::transition::BattleCommand>( &cmd.command_ ) ) {
    std::cout << magic_enum::enum_name( bc->action_ ) << " (" << bc->destination_.x_ << ", " << bc->destination_.y_
              << ')';
  } else {
    std::cout << "non-battle command";
  }
}

}  // namespace

MinimaxAI::MinimaxAI( uint16_t depth ) noexcept : depth_( depth ) {
}

double MinimaxAI::alphaBeta( game::StateBattle& state, unsigned int depth, double alpha, double beta,
                             double init_att_strength, double init_def_strength, SearchStats& stats ) {
  ++stats.nodes_visited_;

  if ( state.viewBattle().isFinished() || depth == 0 ) {
    ++stats.leaf_evaluations_;
    return evaluateBattle( state.viewBattle(), init_att_strength, init_def_strength, depth );
  }

  const auto moves = prepareOrderedMoves( state );
  if ( moves.empty() ) {
    ++stats.leaf_evaluations_;
    return evaluateBattle( state.viewBattle(), init_att_strength, init_def_strength, depth );
  }

  const bool maximizing = isAttackerTurn( state.viewBattle() );
  const std::uint32_t next_depth = depth - 1;

  if ( maximizing ) {
    double best_value = -INF_SCORE;
    for ( const auto& move : moves ) {
      game::StateBattle child_state( *state.getBattle() );
      const auto transition = child_state.applyCommand( move, true );
      const double value =
          std::holds_alternative<game::state::transition::PopState>( transition.transition_ )
              ? evaluateLeaf( child_state.viewBattle(), init_att_strength, init_def_strength, next_depth, stats )
              : alphaBeta( child_state, next_depth, alpha, beta, init_att_strength, init_def_strength, stats );
      best_value = std::max( best_value, value );
      alpha = std::max( alpha, best_value );
      if ( alpha >= beta ) {
        ++stats.cutoffs_;
        break;
      }
    }
    return best_value;
  }

  double best_value = INF_SCORE;
  for ( const auto& move : moves ) {
    game::StateBattle child_state( *state.getBattle() );
    const auto transition = child_state.applyCommand( move, true );
    const double value =
        std::holds_alternative<game::state::transition::PopState>( transition.transition_ )
            ? evaluateLeaf( child_state.viewBattle(), init_att_strength, init_def_strength, next_depth, stats )
            : alphaBeta( child_state, next_depth, alpha, beta, init_att_strength, init_def_strength, stats );
    best_value = std::min( best_value, value );
    beta = std::min( beta, best_value );
    if ( alpha >= beta ) {
      ++stats.cutoffs_;
      break;
    }
  }
  return best_value;
}

void MinimaxAI::printSearchStats( std::chrono::steady_clock::duration elapsed, const SearchStats& stats,
                                  bool attacker_turn, const game::state::transition::UserCommand& best_move,
                                  double best_score, const game::state::transition::UserCommand* second_best_move,
                                  double second_best_score ) const {
  const double elapsed_ms = std::chrono::duration<double, std::milli>( elapsed ).count();
  const double nodes_per_sec =
      ( elapsed_ms > 0.0 ) ? ( ( static_cast<double>( stats.nodes_visited_ ) * 1000.0 ) / elapsed_ms ) : 0.0;

  const auto old_flags = std::cout.flags();
  const auto old_prec = std::cout.precision();
  std::cout << std::fixed << std::setprecision( 6 );

  std::cout << "[Minimax] " << ( attacker_turn ? "atakujący" : "obrońca" ) << " | depth=" << depth_
            << " | czas=" << elapsed_ms << " ms (" << nodes_per_sec << " węzłów/s)\n"
            << "          węzły=" << stats.nodes_visited_ << ", liście=" << stats.leaf_evaluations_
            << ", odcięcia=" << stats.cutoffs_ << '\n'
            << "          best: ";
  printMove( best_move );
  std::cout << " -> ocena=" << best_score << '\n';

  if ( second_best_move != nullptr ) {
    std::cout << "          2nd:  ";
    printMove( *second_best_move );
    std::cout << " -> ocena=" << second_best_score << '\n';
  }

  std::cout.flags( old_flags );
  std::cout.precision( old_prec );
}

game::state::transition::UserCommand MinimaxAI::getBestMove( game::StateBattle& state_battle ) {
  const auto start_time = std::chrono::steady_clock::now();
  if ( state_battle.viewBattle().isFinished() ) {
    return game::state::transition::UserCommand{ game::state::transition::None{} };
  }

  std::shared_ptr<Battle> base_battle = state_battle.getBattle()->copy();
  game::StateBattle root_state( *base_battle );
  auto ordered_moves = prepareOrderedMoves( root_state );
  if ( ordered_moves.empty() ) {
    return game::state::transition::UserCommand{ game::state::transition::None{} };
  }
  if ( ordered_moves.size() == 1 || depth_ == 0 ) {
    return ordered_moves.front();
  }

  const double init_att_strength = armyStrength( *base_battle->getAttacker() );
  const double init_def_strength = armyStrength( *base_battle->getDefender() );
  const bool root_maximizing = isAttackerTurn( root_state.viewBattle() );
  const std::uint32_t next_depth = static_cast<std::uint32_t>( depth_ ) - 1U;

  SearchStats stats{};
  stats.nodes_visited_ = 1;

  double alpha = -INF_SCORE;
  double beta = INF_SCORE;
  double best_score = root_maximizing ? -INF_SCORE : INF_SCORE;
  double second_best_score = best_score;
  std::optional<std::size_t> best_index;
  std::optional<std::size_t> second_best_index;

  for ( std::size_t i = 0; i < ordered_moves.size(); ++i ) {
    game::StateBattle child_state( *base_battle );
    const auto transition = child_state.applyCommand( ordered_moves[i], true );
    const double score =
        std::holds_alternative<game::state::transition::PopState>( transition.transition_ )
            ? evaluateLeaf( child_state.viewBattle(), init_att_strength, init_def_strength, next_depth, stats )
            : alphaBeta( child_state, next_depth, alpha, beta, init_att_strength, init_def_strength, stats );

    const bool is_better =
        !best_index.has_value() || ( root_maximizing ? ( score > best_score ) : ( score < best_score ) );
    if ( is_better ) {
      second_best_index = best_index;
      second_best_score = best_score;
      best_index = i;
      best_score = score;
    } else {
      const bool is_second_better =
          !second_best_index.has_value()
          || ( root_maximizing ? ( score > second_best_score ) : ( score < second_best_score ) );
      if ( is_second_better ) {
        second_best_index = i;
        second_best_score = score;
      }
    }

    if ( root_maximizing ) {
      alpha = std::max( alpha, best_score );
    } else {
      beta = std::min( beta, best_score );
    }
  }

  const game::state::transition::UserCommand& best_move = ordered_moves[*best_index];
  const game::state::transition::UserCommand* second_move =
      second_best_index.has_value() ? &ordered_moves[*second_best_index] : nullptr;
  printSearchStats( std::chrono::steady_clock::now() - start_time, stats, root_maximizing, best_move, best_score,
                    second_move, second_best_score );
  return best_move;
}