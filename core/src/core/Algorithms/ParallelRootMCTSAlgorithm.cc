#include "core/Algorithms/ParallelRootMCTSAlgorithm.h"

#include <chrono>
#include <cstddef>
#include <memory>
#include <thread>
#include <utility>
#include <vector>

#include "core/Battle/Battle.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.hpp"

namespace {
struct ChildStats {
  int visits_ = 0;
  double score_ = 0.0;
};

struct WorkerResult {
  int root_visits_ = 0;
  double root_score_ = 0.0;
  std::vector<ChildStats> children_;
};
}  // namespace

std::size_t ParallelRootMCTSAlgorithm::resolveThreadCount( std::size_t requested ) noexcept {
  if ( requested > 0 ) {
    return requested;
  }
  const unsigned int hw = std::thread::hardware_concurrency();
  return ( hw > 0U ) ? static_cast<std::size_t>( hw ) : std::size_t{ 1 };
}

ParallelRootMCTSAlgorithm::ParallelRootMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                                                      std::size_t max_rollout_size, std::size_t thread_count ) noexcept
    : MCTSAlgorithm( time_limit, moved_by_attacker, max_rollout_size ),
      thread_count_( resolveThreadCount( thread_count ) ) {
}

std::size_t ParallelRootMCTSAlgorithm::getThreadCount() const noexcept {
  return thread_count_;
}

game::state::transition::UserCommand ParallelRootMCTSAlgorithm::getBestMove( game::StateBattle& state_battle ) {
  constexpr static int ITER_COUNT_TO_CHECK_TIME = 31;
  const auto start_time = std::chrono::steady_clock::now();
  const auto deadline = start_time + getTimeLimit();

  auto legal_moves = state_battle.legalCommands();
  if ( legal_moves.empty() ) {
    return game::state::transition::UserCommand{ game::state::transition::None{} };
  }
  if ( legal_moves.size() == 1 ) {
    return legal_moves.front();
  }
  if ( legal_moves.size() == 2 ) {
    // zawsze atakujemy jeśli jest wybór między tylko dwoma akcjami 1:atakiem a 2:czekaniem
    const auto* first = std::get_if<game::state::transition::BattleCommand>( &legal_moves[0].command_ );
    const auto* second = std::get_if<game::state::transition::BattleCommand>( &legal_moves[1].command_ );
    if ( first != nullptr && second != nullptr ) {
      if ( first->action_ == game::state::transition::BattleCommand::Action::ATTACK
           && second->action_ == game::state::transition::BattleCommand::Action::WAIT ) {
        return legal_moves.front();
      }
      if ( first->action_ == game::state::transition::BattleCommand::Action::WAIT
           && second->action_ == game::state::transition::BattleCommand::Action::ATTACK ) {
        return legal_moves.back();
      }
    }
  }
  if ( thread_count_ == 1 ) {
    return MCTSAlgorithm::getBestMove( state_battle );
  }

  std::shared_ptr<Battle> base_battle = state_battle.getBattle()->copy();
  const bool root_attacker = isAttackerTurnState( *base_battle );
  const double initial_attacker_strength = calculateArmyStrength( *base_battle->getAttacker() );
  const double initial_defender_strength = calculateArmyStrength( *base_battle->getDefender() );
  err::passCondOrAbort( initial_attacker_strength > 0.0 && initial_defender_strength > 0.0, initial_attacker_strength,
                        initial_defender_strength );
  std::vector<std::shared_ptr<Battle>> thread_battles;
  thread_battles.reserve( thread_count_ );
  for ( std::size_t i = 0; i < thread_count_; ++i ) {
    thread_battles.push_back( base_battle->copy() );
  }

  std::vector<WorkerResult> results( thread_count_ );

  auto run_worker = [&]( std::size_t worker_idx ) {
    Battle& local_base_battle = *thread_battles[worker_idx];
    game::StateBattle sim_state( local_base_battle );

    MCTSNode local_root{ nullptr, game::state::transition::UserCommand{ game::state::transition::None{} },
                         root_attacker };
    local_root.setMoves( legal_moves, root_attacker );
    int iter = 0;
    while ( ( ( ITER_COUNT_TO_CHECK_TIME & iter++ ) != 0 ) || std::chrono::steady_clock::now() < deadline ) {
      sim_state.setBattle( local_base_battle );
      auto [selected_node, is_terminal] = local_root.selection( sim_state );
      auto [target_node, eval_directly] =
          is_terminal ? std::pair{ selected_node, true } : selected_node->nodeExpansion( sim_state );

      const double value = eval_directly ? evaluateBattleState( sim_state.viewBattle(), initial_attacker_strength,
                                                                initial_defender_strength )
                                         : rollout( sim_state, initial_attacker_strength, initial_defender_strength );

      target_node->backPropagate( value );
    }

    WorkerResult& out = results[worker_idx];
    out.root_visits_ = local_root.getVisits();
    out.root_score_ = local_root.getScore();
    const auto& local_children = local_root.getChildren();
    out.children_.reserve( local_children.size() );
    for ( const auto& child : local_children ) {
      out.children_.push_back( ChildStats{ .visits_ = child.getVisits(), .score_ = child.getScore() } );
    }
  };

  {
    std::vector<std::jthread> workers;
    workers.reserve( thread_count_ - 1 );
    for ( std::size_t i = 1; i < thread_count_; ++i ) {
      workers.emplace_back( run_worker, i );
    }
    run_worker( 0 );
  }

  MCTSNode merged_root{ nullptr, game::state::transition::UserCommand{ game::state::transition::None{} },
                        root_attacker };
  merged_root.setMoves( std::move( legal_moves ), root_attacker );

  for ( const auto& result : results ) {
    merged_root.mergeStats( result.root_visits_, result.root_score_ );
    for ( std::size_t i = 0; i < result.children_.size(); ++i ) {
      merged_root.mergeChildStats( i, result.children_[i].visits_, result.children_[i].score_ );
    }
  }

  MCTSNode& best_child = merged_root.getBestChild();

  merged_root.printSearchStats( std::chrono::steady_clock::now() - start_time, best_child, getMaxRolloutSize() );
  return best_child.getMove();
}