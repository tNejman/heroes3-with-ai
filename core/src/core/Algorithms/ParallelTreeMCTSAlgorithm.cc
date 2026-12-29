#include "core/Algorithms/ParallelTreeMCTSAlgorithm.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <magic_enum/magic_enum.hpp>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "core/Algorithms/RandomGenerator.hpp"
#include "core/Battle/Battle.h"
#include "core/Character/Character.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"

namespace {
constexpr inline double INF_SCORE = std::numeric_limits<double>::infinity();
}  // namespace

/* === @ParallelMCTSNode === */

ParallelTreeMCTSAlgorithm::ParallelMCTSNode::ParallelMCTSNode( ParallelMCTSNode* parent, UserCommand move,
                                                               bool moved_by_attacker ) noexcept
    : parent_( parent ), moved_by_attacker_( moved_by_attacker ), move_( std::move( move ) ) {
}

const std::vector<std::unique_ptr<ParallelTreeMCTSAlgorithm::ParallelMCTSNode>>&
ParallelTreeMCTSAlgorithm::ParallelMCTSNode::getChildren() const noexcept {
  return children_;
}

UserCommand ParallelTreeMCTSAlgorithm::ParallelMCTSNode::getMove() const noexcept {
  return move_;
}

int ParallelTreeMCTSAlgorithm::ParallelMCTSNode::getVisits() const noexcept {
  std::scoped_lock lock( mutex_ );
  return visits_;
}

int ParallelTreeMCTSAlgorithm::ParallelMCTSNode::getVirtualVisits() const noexcept {
  std::scoped_lock lock( mutex_ );
  return virtual_visits_;
}

double ParallelTreeMCTSAlgorithm::ParallelMCTSNode::getScore() const noexcept {
  std::scoped_lock lock( mutex_ );
  return score_;
}

double ParallelTreeMCTSAlgorithm::ParallelMCTSNode::uctValueUnlocked( int parent_effective_visits,
                                                                      double cp_constant ) const noexcept {
  const int effective_visits = visits_ + virtual_visits_;
  if ( effective_visits == 0 ) {
    return INF_SCORE;
  }

  // virtual loss zwiększa wyłącznie mianownik (dodatkowa wizyta bez dodawania wyniku).
  const double safe_parent_visits = static_cast<double>( std::max( 1, parent_effective_visits ) );
  const auto eff_v = static_cast<double>( effective_visits );
  return ( score_ / eff_v ) + ( cp_constant * std::sqrt( std::log( safe_parent_visits ) / eff_v ) );
}

ParallelTreeMCTSAlgorithm::ParallelMCTSNode*
ParallelTreeMCTSAlgorithm::ParallelMCTSNode::selectBestChildAndApplyVirtualLossUnlocked( double cp_constant ) noexcept {
  assert( !children_.empty() );
  const int parent_effective_visits = visits_ + virtual_visits_;

  ParallelMCTSNode* best_child = children_.front().get();
  double best_uct = -INF_SCORE;

  for ( const auto& child_ptr : children_ ) {
    ParallelMCTSNode* child = child_ptr.get();
    std::scoped_lock child_lock( child->mutex_ );
    const double uct = child->uctValueUnlocked( parent_effective_visits, cp_constant );
    if ( uct > best_uct ) {
      best_child = child;
      best_uct = uct;
      if ( uct == INF_SCORE ) {
        // Dziecko nieodwiedzone (rzeczywiste i wirtualne wizyty == 0): nakładamy virtual loss od razu.
        child->virtual_visits_ += VIRTUAL_LOSS_VISITS;
        return best_child;
      }
    }
  }

  // W czasie trzymania mutex_ rodzica żaden inny wątek nie wybiera dziecka z tego samego węzła,
  // a backPropagate() nigdy nie blokuje rodzica mając zablokowane dziecko — brak ryzyka zakleszczenia.
  std::scoped_lock best_lock( best_child->mutex_ );
  best_child->virtual_visits_ += VIRTUAL_LOSS_VISITS;
  return best_child;
}

void ParallelTreeMCTSAlgorithm::ParallelMCTSNode::setMovesUnlocked( std::vector<UserCommand>&& moves,
                                                                    bool moved_by_attacker ) {
  children_.reserve( children_.size() + moves.size() );
  for ( auto& move : moves ) {
    children_.emplace_back( std::make_unique<ParallelMCTSNode>( this, std::move( move ), moved_by_attacker ) );
  }
}

void ParallelTreeMCTSAlgorithm::ParallelMCTSNode::setMoves( std::vector<UserCommand>&& moves, bool moved_by_attacker ) {
  std::scoped_lock lock( mutex_ );
  setMovesUnlocked( std::move( moves ), moved_by_attacker );
}

ParallelTreeMCTSAlgorithm::ParallelMCTSNode& ParallelTreeMCTSAlgorithm::ParallelMCTSNode::getBestChild() noexcept {
  assert( !children_.empty() );
  ParallelMCTSNode* best_child = children_.front().get();
  double best_avg = -INF_SCORE;

  for ( const auto& child_ptr : children_ ) {
    ParallelMCTSNode* child = child_ptr.get();
    if ( child->visits_ == 0 ) {
      continue;
    }
    const double avg_score = child->score_ / static_cast<double>( child->visits_ );
    if ( avg_score > best_avg ) {
      best_child = child;
      best_avg = avg_score;
    }
  }
  return *best_child;
}

std::pair<ParallelTreeMCTSAlgorithm::ParallelMCTSNode*, bool>
ParallelTreeMCTSAlgorithm::ParallelMCTSNode::selectAndExpand( game::StateBattle& sim_state, double cp_constant ) {
  // Wejście do korzenia z virtual loss (utrzymuje poprawny licznik parent_effective_visits).
  {
    std::scoped_lock root_lock( mutex_ );
    virtual_visits_ += VIRTUAL_LOSS_VISITS;
  }

  ParallelMCTSNode* current = this;
  while ( true ) {
    ParallelMCTSNode* next_child = nullptr;
    UserCommand move_to_apply{ None{} };
    bool should_stop = false;
    bool is_terminal = false;

    {
      std::scoped_lock lock( current->mutex_ );

      if ( !current->children_.empty() ) {
        // Węzeł został już rozwinięty (np. przez inny wątek w międzyczasie) — kontynuujemy selekcję.
        next_child = current->selectBestChildAndApplyVirtualLossUnlocked( cp_constant );
        move_to_apply = next_child->move_;
      } else if ( current->is_terminal_ || sim_state.viewBattle().isFinished() ) {
        current->is_terminal_ = true;
        should_stop = true;
        is_terminal = true;
      } else if ( current->visits_ == 0 ) {
        // Ekspansja zależy wyłącznie od rzeczywistej liczby wizyt (visits_ > 0), nie od virtual_visits_.
        should_stop = true;
        is_terminal = false;
      } else {
        const bool attacker_moves = isAttackerTurnState( sim_state.viewBattle() );
        auto legal_commands = sim_state.legalCommands();
        if ( legal_commands.empty() ) {
          current->is_terminal_ = true;
          should_stop = true;
          is_terminal = true;
        } else {
          current->setMovesUnlocked( std::move( legal_commands ), attacker_moves );
          next_child = randomElement( current->children_ ).get();
          {
            std::scoped_lock child_lock( next_child->mutex_ );
            next_child->virtual_visits_ += VIRTUAL_LOSS_VISITS;
          }
          move_to_apply = next_child->move_;
          should_stop = true;
          is_terminal = false;
        }
      }
    }  // Zwolnienie spinlocka PRZED wywołaniem sim_state.applyCommand().

    if ( next_child != nullptr ) {
      const auto transition = sim_state.applyCommand( move_to_apply, true );
      if ( std::holds_alternative<game::PopState>( transition ) ) {
        std::scoped_lock child_lock( next_child->mutex_ );
        next_child->is_terminal_ = true;
        return { next_child, true };
      }
      if ( should_stop ) {
        return { next_child, is_terminal };
      }
      current = next_child;
      continue;
    }

    if ( should_stop ) {
      return { current, is_terminal };
    }
  }
}

void ParallelTreeMCTSAlgorithm::ParallelMCTSNode::backPropagate( double value ) noexcept {
  ParallelMCTSNode* current = this;
  while ( current != nullptr ) {
    ParallelMCTSNode* parent = nullptr;
    {
      std::scoped_lock lock( current->mutex_ );
      assert( current->virtual_visits_ >= VIRTUAL_LOSS_VISITS );
      current->virtual_visits_ -= VIRTUAL_LOSS_VISITS;
      current->score_ += current->moved_by_attacker_ ? value : ( 1.0 - value );
      ++current->visits_;
      parent = current->parent_;
    }
    current = parent;
  }
}

void ParallelTreeMCTSAlgorithm::ParallelMCTSNode::printSearchStats( std::chrono::steady_clock::duration elapsed,
                                                                    const ParallelMCTSNode& best_child,
                                                                    std::size_t thread_count,
                                                                    double cp_constant ) const {
  const double elapsed_ms = std::chrono::duration<double, std::milli>( elapsed ).count();
  const double sims_per_sec = ( elapsed_ms > 0.0 ) ? ( ( static_cast<double>( visits_ ) * 1000.0 ) / elapsed_ms ) : 0.0;

  std::size_t total_nodes = 0;
  std::size_t visited_nodes = 0;
  std::size_t internal_nodes = 0;
  std::size_t leaf_nodes = 0;
  std::size_t total_children_of_internal = 0;
  std::size_t max_depth = 0;
  std::size_t max_visited_depth = 0;
  std::size_t leaf_depth_sum = 0;
  std::size_t leaked_virtual_visits = 0;

  std::vector<std::pair<const ParallelMCTSNode*, std::size_t>> stack;
  stack.reserve( std::size_t{ 1024 } );
  stack.emplace_back( this, std::size_t{ 0 } );

  while ( !stack.empty() ) {
    const auto [cur, depth] = stack.back();
    stack.pop_back();

    ++total_nodes;
    max_depth = std::max( max_depth, depth );

    assert( cur->virtual_visits_ == 0 );
    if ( cur->virtual_visits_ != 0 ) {
      leaked_virtual_visits += static_cast<std::size_t>( std::abs( cur->virtual_visits_ ) );
    }

    if ( cur->visits_ > 0 ) {
      ++visited_nodes;
      max_visited_depth = std::max( max_visited_depth, depth );
    }

    if ( cur->children_.empty() ) {
      ++leaf_nodes;
      leaf_depth_sum += depth;
    } else {
      ++internal_nodes;
      total_children_of_internal += cur->children_.size();
      for ( const auto& child_ptr : cur->children_ ) {
        stack.emplace_back( child_ptr.get(), depth + std::size_t{ 1 } );
      }
    }
  }

  std::size_t unvisited_root_children = 0;
  const ParallelMCTSNode* second_best = nullptr;
  double second_best_uct = -INF_SCORE;
  for ( const auto& child_ptr : children_ ) {
    const ParallelMCTSNode* child = child_ptr.get();
    if ( child->visits_ == 0 ) {
      ++unvisited_root_children;
    }
    if ( child != &best_child ) {
      const double tmp_uct = child->uctValueUnlocked( visits_, cp_constant );
      if ( second_best == nullptr || tmp_uct > second_best_uct ) {
        second_best = child;
        second_best_uct = tmp_uct;
      }
    }
  }

  const double avg_leaf_depth =
      ( leaf_nodes > 0 ) ? ( static_cast<double>( leaf_depth_sum ) / static_cast<double>( leaf_nodes ) ) : 0.0;
  const double avg_branching =
      ( internal_nodes > 0 )
          ? ( static_cast<double>( total_children_of_internal ) / static_cast<double>( internal_nodes ) )
          : 0.0;
  const double approx_kib = static_cast<double>( total_nodes * sizeof( ParallelMCTSNode ) ) / 1024.0;

  auto print_move = []( const UserCommand& cmd ) {
    if ( const auto* bc = std::get_if<BattleCommand>( &cmd ) ) {
      std::cout << magic_enum::enum_name( bc->action ) << " (" << bc->destination.x_ << ", " << bc->destination.y_
                << ')';
    } else {
      std::cout << "non-battle command";
    }
  };

  auto print_node_metrics = [this, cp_constant]( const ParallelMCTSNode& node ) {
    const double share =
        ( visits_ > 0 ) ? ( ( static_cast<double>( node.visits_ ) * 100.0 ) / static_cast<double>( visits_ ) ) : 0.0;
    const double avg_score = ( node.visits_ > 0 ) ? ( node.score_ / static_cast<double>( node.visits_ ) ) : 0.0;
    std::cout << node.visits_ << " wizyt (" << share << "%), śr. wynik=" << avg_score
              << ", uct = " << node.uctValueUnlocked( visits_, cp_constant );
  };

  const auto old_flags = std::cout.flags();
  const auto old_prec = std::cout.precision();
  std::cout << std::fixed << std::setprecision( 6 );

  std::cout << "[ParallelTreeMCTS] " << ( best_child.moved_by_attacker_ ? "atakujący" : "obrońca" )
            << " | wątki=" << thread_count << " | Cp=" << cp_constant << " | symulacje=" << visits_
            << " | czas=" << elapsed_ms << " ms (" << sims_per_sec << " sym/s)\n"
            << "                   węzły=" << total_nodes << " (odwiedzone=" << visited_nodes
            << ", liście=" << leaf_nodes << ", ~" << approx_kib << " KiB samych węzłów)\n"
            << "                   głębokość: maks. odwiedzona=" << max_visited_depth
            << ", maks. rozwinięta=" << max_depth << ", śr. liści=" << avg_leaf_depth << '\n'
            << "                   rozgałęzienie: korzeń=" << children_.size()
            << " (nieodwiedzone=" << unvisited_root_children << "), śr. wewn.=" << avg_branching << '\n';

  if ( leaked_virtual_visits != 0 ) {
    std::cout << "                   UWAGA: pozostałe wirtualne wizyty=" << leaked_virtual_visits << '\n';
  }

  std::cout << "                   best: ";
  print_move( best_child.move_ );
  std::cout << " -> ";
  print_node_metrics( best_child );
  std::cout << '\n';

  if ( second_best != nullptr ) {
    std::cout << "                   2nd:  ";
    print_move( second_best->move_ );
    std::cout << " -> ";
    print_node_metrics( *second_best );
    std::cout << '\n';
  }

  std::cout.flags( old_flags );
  std::cout.precision( old_prec );
}

/* === @ParallelTreeMCTSAlgorithm === */

ParallelTreeMCTSAlgorithm::ParallelTreeMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                                                      std::size_t thread_count, double cp_constant ) noexcept
    : MCTSAlgorithm( time_limit, moved_by_attacker ),
      thread_count_( thread_count == 0 ? std::size_t{ 1 } : thread_count ),
      cp_constant_( cp_constant ) {
  assert( std::isfinite( cp_constant_ ) && cp_constant_ >= 0.0 );
}

std::size_t ParallelTreeMCTSAlgorithm::getThreadCount() const noexcept {
  return thread_count_;
}

double ParallelTreeMCTSAlgorithm::getCpConstant() const noexcept {
  return cp_constant_;
}

void ParallelTreeMCTSAlgorithm::runWorker( ParallelMCTSNode& root, Battle& base_battle, Spinlock& copy_lock,
                                           std::chrono::steady_clock::time_point deadline,
                                           double initial_attacker_strength, double initial_defender_strength ) {
  constexpr static std::size_t ITER_COUNT_TO_CHECK_TIME = 31;

  // Każdy wątek tworzy własną, niezależną kopię bitwy.
  // Krótka blokada chroni jednorazowy odczyt base_battle.copy() (metoda Battle::copy() nie jest const).
  std::shared_ptr<Battle> thread_base_battle;
  {
    std::scoped_lock copy_guard( copy_lock );
    thread_base_battle = base_battle.copy();
  }
  game::StateBattle sim_state( *thread_base_battle );

  bool first_iter = true;
  std::size_t iter = 0;
  while ( ( ( ITER_COUNT_TO_CHECK_TIME & iter++ ) != 0 ) || std::chrono::steady_clock::now() < deadline ) {
    if ( first_iter ) {
      first_iter = false;
    } else {
      sim_state.setBattle( *thread_base_battle );
    }

    auto [leaf_node, is_terminal] = root.selectAndExpand( sim_state, cp_constant_ );

    // Faza symulacji (rollout) oraz ewaluacji wykonywana jest całkowicie poza blokadami drzewa.
    // Wywołanie rollout() jest wirtualne — klasy pochodne mogą ją nadpisać (musi być thread-safe).
    const double value = is_terminal ? evaluateBattleState( sim_state.viewBattle(), initial_attacker_strength,
                                                            initial_defender_strength )
                                     : rollout( sim_state, initial_attacker_strength, initial_defender_strength );

    leaf_node->backPropagate( value );
  }
}

UserCommand ParallelTreeMCTSAlgorithm::getBestMove( game::StateBattle& state_battle ) {
  const auto start_time = std::chrono::steady_clock::now();
  const auto deadline = start_time + getTimeLimit();

  auto legal_moves = state_battle.legalCommands();
  if ( legal_moves.empty() ) {
    return UserCommand{ None{} };
  }
  if ( legal_moves.size() == 1 ) {
    return legal_moves.front();
  }

  if ( legal_moves.size() == 2 ) {
    // Zawsze atakujemy, jeśli jest wybór wyłącznie między atakiem a czekaniem.
    const auto* first = std::get_if<BattleCommand>( &legal_moves[0] );
    const auto* second = std::get_if<BattleCommand>( &legal_moves[1] );
    if ( first != nullptr && second != nullptr ) {
      if ( first->action == BattleCommand::Action::ATTACK && second->action == BattleCommand::Action::WAIT ) {
        return legal_moves.front();
      }
      if ( first->action == BattleCommand::Action::WAIT && second->action == BattleCommand::Action::ATTACK ) {
        return legal_moves.back();
      }
    }
  }

  const bool root_attacker = isAttackerTurnState( state_battle.viewBattle() );
  ParallelMCTSNode root{ nullptr, UserCommand{ None{} }, root_attacker };
  root.setMoves( std::move( legal_moves ), root_attacker );

  std::shared_ptr<Battle> base_battle = state_battle.getBattle()->copy();
  const double initial_attacker_strength = calculateArmyStrength( *base_battle->getAttacker() );
  const double initial_defender_strength = calculateArmyStrength( *base_battle->getDefender() );

  Spinlock copy_lock;
  {
    std::vector<std::jthread> workers;
    if ( thread_count_ > 1 ) {
      workers.reserve( thread_count_ - 1 );
      for ( std::size_t i = 1; i < thread_count_; ++i ) {
        workers.emplace_back( [this, &root, &base_battle, &copy_lock, deadline, initial_attacker_strength,
                               initial_defender_strength]() {
          runWorker( root, *base_battle, copy_lock, deadline, initial_attacker_strength, initial_defender_strength );
        } );
      }
    }

    // Wątek wywołujący również wykonuje pracę — łączna liczba wątków wynosi dokładnie thread_count_.
    runWorker( root, *base_battle, copy_lock, deadline, initial_attacker_strength, initial_defender_strength );
  }  // Wszystkie wątki std::jthread są tutaj dołączone (join) przed odczytem wyników z drzewa.

  ParallelMCTSNode& best_child = root.getBestChild();
  root.printSearchStats( std::chrono::steady_clock::now() - start_time, best_child, thread_count_, cp_constant_ );
  return best_child.getMove();
}