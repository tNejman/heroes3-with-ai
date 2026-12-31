#include "core/Algorithms/MCTSAlgorithm.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <limits>
#include <numbers>
#include <utility>
#include <variant>
#include <vector>

#include <sys/types.h>

#include <aux/Err.hpp>

#include "core/Algorithms/RandomGenerator.hpp"
#include "core/Battle/Battle.h"
#include "core/Game/StateBattle.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Unit/UnitStack.h"
constexpr inline double INF_SCORE = std::numeric_limits<double>::infinity();
constexpr inline double CP_CONSTANT = std::numbers::sqrt2;

namespace {
// helper
bool isAttackerTurn( const Battle& battle ) noexcept {
  const UnitStack* active = battle.getUnitInAction();
  if ( active == nullptr ) {
    return false;
  }
  return std::ranges::any_of( battle.getAttackingArmy(), [active]( const auto& u ) { return &u.get() == active; } );
}
double armyStrength( const Character& ch ) noexcept {
  double total = 0.0;
  for ( const auto& maybe_unit : ch.army().getParty() ) {
    if ( maybe_unit && maybe_unit->getSize() != 0 && maybe_unit->isAlive() ) {
      total += maybe_unit->getEffectiveFightValue();
    }
  }
  return total;
}

double evaluateBattle( const Battle& final_battle, double init_att_strength, double init_def_strength ) noexcept {
  constexpr double NORMALIZATION_CONST = 0.5;
  constexpr double WIN_CONST = 0.5;
  constexpr double NORMALIZATION_FACTOR = 0.5;

  const auto state = final_battle.getState();

  // const double att_ratio =
  //     ( state == battle::State::WIN_DEFENDER ) ? 0.0 : armyStrength( *final_battle.getAttacker() ) /
  //     init_att_strength;
  // const double def_ratio =
  //     ( state == battle::State::WIN_ATTACKER ) ? 0.0 : armyStrength( *final_battle.getDefender() ) /
  //     init_def_strength;
  double to_return =
      ( ( NORMALIZATION_CONST
          + ( ( ( armyStrength( *final_battle.getAttacker() ) - armyStrength( *final_battle.getDefender() ) )
                / ( init_att_strength + init_def_strength ) )
              * NORMALIZATION_FACTOR ) )
        * ( 1 - WIN_CONST ) )
      + ( ( ( ( state == battle::State::WIN_ATTACKER ) * NORMALIZATION_FACTOR )
            - ( ( state == battle::State::WIN_DEFENDER ) * NORMALIZATION_FACTOR ) + 0.5 )
          * WIN_CONST );
  err::passCondOrAbort( std::isfinite( to_return ), armyStrength( *final_battle.getAttacker() ),
                        armyStrength( *final_battle.getDefender() ), init_att_strength, init_def_strength );

  return to_return;
}
}  // namespace

MCTSAlgorithm::MCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                              std::size_t max_rollout_size ) noexcept
    : time_limit_( time_limit ),
      max_rollout_size_( max_rollout_size == 0 ? std::size_t{ 1 } : max_rollout_size ),
      base_node_( nullptr, game::state::transition::UserCommand{ game::state::transition::None{} },
                  moved_by_attacker ) {};

MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode& parent, const game::state::transition::UserCommand& move ) noexcept
    : parent_( &parent ), move_( move ) {};
MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode* parent, const game::state::transition::UserCommand& move,
                                   bool moved_by_attacker ) noexcept
    : parent_( parent ), moved_by_attacker_( moved_by_attacker ), move_( move ) {
}
MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode&& other ) noexcept
    : parent_( other.parent_ ),
      visits_( other.visits_ ),
      score_( other.score_ ),
      moved_by_attacker_( other.moved_by_attacker_ ),
      move_( other.move_ ),
      children_( std::move( other.children_ ) ) {
  for ( auto& child : children_ ) {
    child.parent_ = this;
  }
}

MCTSAlgorithm::MCTSNode& MCTSAlgorithm::MCTSNode::operator=( MCTSNode&& other ) noexcept {
  if ( this != &other ) {
    parent_ = other.parent_;
    visits_ = other.visits_;
    score_ = other.score_;
    moved_by_attacker_ = other.moved_by_attacker_;
    move_ = other.move_;
    children_ = std::move( other.children_ );
    for ( auto& child : children_ ) {
      child.parent_ = this;
    }
  }
  return *this;
}

int MCTSAlgorithm::MCTSNode::getVisits() const noexcept {
  return visits_;
}

double MCTSAlgorithm::MCTSNode::getScore() const noexcept {
  return score_;
}

std::size_t MCTSAlgorithm::getMaxRolloutSize() const noexcept {
  return max_rollout_size_;
}

void MCTSAlgorithm::MCTSNode::mergeStats( int visits, double score ) noexcept {
  visits_ += visits;
  score_ += score;
}

void MCTSAlgorithm::MCTSNode::mergeChildStats( std::size_t index, int visits, double score ) noexcept {
  assert( index < children_.size() );
  children_[index].mergeStats( visits, score );
}

void MCTSAlgorithm::MCTSNode::printSearchStats( std::chrono::steady_clock::duration elapsed, const MCTSNode& best_child,
                                                std::size_t max_rollout_size ) const {
  // AI made printout function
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

  std::vector<std::pair<const MCTSNode*, std::size_t>> stack;
  stack.reserve( std::size_t{ 1024 } );
  stack.emplace_back( this, std::size_t{ 0 } );

  while ( !stack.empty() ) {
    const auto [cur, depth] = stack.back();
    stack.pop_back();

    ++total_nodes;
    max_depth = std::max( max_depth, depth );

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
      for ( const auto& child : cur->children_ ) {
        stack.emplace_back( &child, depth + std::size_t{ 1 } );
      }
    }
  }

  std::size_t unvisited_root_children = 0;
  const MCTSNode* second_best = nullptr;
  double second_best_uct = -INF_SCORE;
  for ( const auto& child : children_ ) {
    if ( child.visits_ == 0 ) {
      ++unvisited_root_children;
    }
    if ( &child != &best_child ) {
      const double tmp_uct = child.uctValue();
      if ( second_best == nullptr || tmp_uct > second_best_uct ) {
        second_best = &child;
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
  const double approx_kib = static_cast<double>( total_nodes * sizeof( MCTSNode ) ) / 1024.0;

  auto print_move = []( const game::state::transition::UserCommand& cmd ) {
    if ( const auto* bc = std::get_if<game::state::transition::BattleCommand>( &cmd.command_ ) ) {
      std::cout << magic_enum::enum_name( bc->action_ ) << " (" << bc->destination_.x_ << ", " << bc->destination_.y_
                << ')';
    } else {
      std::cout << "non-battle command";
    }
  };

  auto print_node_metrics = [this]( const MCTSNode& node ) {
    const double share =
        ( visits_ > 0 ) ? ( ( static_cast<double>( node.visits_ ) * 100.0 ) / static_cast<double>( visits_ ) ) : 0.0;
    const double avg_score = ( node.visits_ > 0 ) ? ( node.score_ / static_cast<double>( node.visits_ ) ) : 0.0;
    std::cout << node.visits_ << " wizyt (" << share << "%), śr. wynik=" << avg_score << ", uct = " << node.uctValue();
  };

  const auto old_flags = std::cout.flags();
  const auto old_prec = std::cout.precision();
  std::cout << std::fixed << std::setprecision( 6 );

  std::cout << "[MCTS] " << ( best_child.moved_by_attacker_ ? "atakujący" : "obrońca" )
            << " | max_rollout=" << max_rollout_size << " | symulacje=" << visits_ << " | czas=" << elapsed_ms
            << " ms (" << sims_per_sec << " sym/s)\n"
            << "       węzły=" << total_nodes << " (odwiedzone=" << visited_nodes << ", liście=" << leaf_nodes << ", ~"
            << approx_kib << " KiB samych węzłów)\n"
            << "       głębokość: maks. odwiedzona=" << max_visited_depth << ", maks. rozwinięta=" << max_depth
            << ", śr. liści=" << avg_leaf_depth << '\n'
            << "       rozgałęzienie: korzeń=" << children_.size() << " (nieodwiedzone=" << unvisited_root_children
            << "), śr. wewn.=" << avg_branching << '\n'
            << "       best: ";
  print_move( best_child.move_ );
  std::cout << " -> ";
  print_node_metrics( best_child );
  std::cout << '\n';

  if ( second_best != nullptr ) {
    std::cout << "       2nd:  ";
    print_move( second_best->move_ );
    std::cout << " -> ";
    print_node_metrics( *second_best );
    std::cout << '\n';
  }

  std::cout.flags( old_flags );
  std::cout.precision( old_prec );
}
const std::vector<MCTSAlgorithm::MCTSNode>& MCTSAlgorithm::MCTSNode::getChildren() const noexcept {
  return children_;
}
game::state::transition::UserCommand MCTSAlgorithm::MCTSNode::getMove() const noexcept {
  return move_;
}

std::chrono::milliseconds MCTSAlgorithm::getTimeLimit() const noexcept {
  return time_limit_;
}

bool MCTSAlgorithm::isAttackerTurnState( const Battle& battle ) noexcept {
  return isAttackerTurn( battle );
}

double MCTSAlgorithm::calculateArmyStrength( const Character& ch ) noexcept {
  return armyStrength( ch );
}

MCTSAlgorithm::MCTSNode& MCTSAlgorithm::MCTSNode::getBestChild() noexcept {
  double best_uct = NAN;
  double tmp_uct = NAN;
  MCTSNode* best_child = &children_.front();
  best_uct = 0.0;

  for ( auto& child : children_ ) {
    tmp_uct = child.score_ / child.visits_;
    if ( tmp_uct > best_uct ) {
      best_child = &child;
      best_uct = tmp_uct;
      if ( tmp_uct == INF_SCORE ) {
        break;
      }
    }
  }
  return *best_child;
}

MCTSAlgorithm::MCTSNode& MCTSAlgorithm::MCTSNode::getBestChildWithUCT() noexcept {
  double best_uct = NAN;
  double tmp_uct = NAN;
  MCTSNode* best_child = &children_.front();
  best_uct = 0.0;

  for ( auto& child : children_ ) {
    tmp_uct = child.uctValue();
    if ( tmp_uct > best_uct ) {
      best_child = &child;
      best_uct = tmp_uct;
      if ( tmp_uct == INF_SCORE ) {
        break;
      }
    }
  }
  return *best_child;
}

MCTSAlgorithm::MCTSNode& MCTSAlgorithm::MCTSNode::getMostVisitedChild() noexcept {
  int best_visited = 0;
  int tmp_visited = 0;
  assert( !children_.empty() );
  MCTSNode* best_child = &children_.front();
  best_visited = 0;
  std::vector<std::pair<MCTSAlgorithm::MCTSNode*, double>> candidates = {};
  for ( auto& child : children_ ) {
    tmp_visited = child.visits_;
    if ( tmp_visited > best_visited ) {
      best_child = &child;
      best_visited = tmp_visited;
    }
  }
  for ( auto& child : children_ ) {
    tmp_visited = child.visits_;
    if ( tmp_visited == best_visited ) {
      candidates.emplace_back( &child, 0 );
    }
  }
  if ( candidates.size() > 1 ) {
    best_child = candidates.front().first;
    double best_candidate = best_child->uctValue();
    for ( auto& candidate : candidates ) {
      candidate.second = candidate.first->uctValue();
      if ( candidate.second > best_candidate ) {
        best_child = candidate.first;
        best_candidate = candidate.second;
      }
    }
  }
  return *best_child;
}

void MCTSAlgorithm::MCTSNode::setMoves( const std::vector<game::state::transition::UserCommand>& moves,
                                        bool moved_by_attacker ) {
  this->children_.reserve( this->children_.size() + moves.size() );
  for ( const auto& move : moves ) {
    this->children_.emplace_back( this, move, moved_by_attacker );
  }
}
void MCTSAlgorithm::MCTSNode::setMoves( std::vector<game::state::transition::UserCommand>&& moves,
                                        bool moved_by_attacker ) {
  this->children_.reserve( this->children_.size() + moves.size() );
  for ( auto& move : std::move( moves ) ) {
    this->children_.emplace_back( this, move, moved_by_attacker );
  }
}

double MCTSAlgorithm::MCTSNode::uctValue() const noexcept {
  assert( parent_ );
  // first time
  if ( visits_ == 0 ) {
    return INF_SCORE;  // pick instantly
  }
  return ( score_ / static_cast<double>( visits_ ) ) + ( CP_CONSTANT * sqrt( std::log( parent_->visits_ ) / visits_ ) );
}

std::pair<MCTSAlgorithm::MCTSNode*, bool> MCTSAlgorithm::MCTSNode::selection(
    game::StateBattle& state_battle ) noexcept {
  MCTSNode* current = this;
  while ( !current->children_.empty() ) {
    current = &current->getBestChildWithUCT();
    auto state = state_battle.applyCommand( current->getMove(), true );
    if ( std::holds_alternative<game::state::transition::PopState>( state.transition_ ) ) {
      return std::make_pair( current, true );
    }
  }
  return std::make_pair( current, false );
}

std::pair<MCTSAlgorithm::MCTSNode*, bool> MCTSAlgorithm::MCTSNode::nodeExpansion( game::StateBattle& state_battle ) {
  err::passCondOrAbort( children_.empty() );
  if ( state_battle.viewBattle().isFinished() ) {
    return std::make_pair( this, true );
  }
  if ( visits_ != 0 ) {
    const bool attacker_moves = isAttackerTurn( state_battle.viewBattle() );
    this->setMoves( state_battle.legalCommands(), attacker_moves );
  }
  if ( children_.empty() ) {
    return std::make_pair( this, true );
  }
  MCTSAlgorithm::MCTSNode* to_return_node = &randomElement( children_ );
  auto state = state_battle.applyCommand( to_return_node->move_, true );
  if ( std::holds_alternative<game::state::transition::PopState>( state.transition_ ) ) {
    return std::make_pair( to_return_node, true );
  }
  return std::make_pair( to_return_node, false );
}

double MCTSAlgorithm::evaluateBattleState( const Battle& final_battle, double init_att_strength,
                                           double init_def_strength ) noexcept {
  return evaluateBattle( final_battle, init_att_strength, init_def_strength );
}

double MCTSAlgorithm::rollout( game::StateBattle& state_battle, double initial_attack_army,
                               double initial_defender_army ) noexcept {
  std::size_t iters = 0;
  game::state::transition::StateTransition state_transition = game::state::transition::NoTransition{};
  while ( !std::holds_alternative<game::state::transition::PopState>( state_transition.transition_ )
          && iters++ < max_rollout_size_ ) {
    const auto legal_moves = state_battle.legalCommands();
    if ( legal_moves.empty() ) {
      break;
    }
    state_transition = state_battle.applyCommand( randomElement( legal_moves ), true );
  }

  const Battle& final_battle = state_battle.viewBattle();

  return evaluateBattle( final_battle, initial_attack_army, initial_defender_army );
}

void MCTSAlgorithm::MCTSNode::backPropagate( double value ) noexcept {
  MCTSNode* current = this;
  while ( current != nullptr ) {
    current->score_ += current->moved_by_attacker_ ? value : ( 1.0 - value );
    current->visits_++;
    current = current->parent_;
  }
}

game::state::transition::UserCommand MCTSAlgorithm::getBestMove( game::StateBattle& state_battle ) {
  constexpr static int ITER_COUNT_TO_CHECK_TIME = 31;
  const auto start_time = std::chrono::steady_clock::now();
  const auto deadline = std::chrono::steady_clock::now() + time_limit_;
  auto legal_moves = state_battle.legalCommands();
  if ( legal_moves.empty() ) {
    return game::state::transition::UserCommand{ game::state::transition::None{} };
  }
  if ( legal_moves.size() == 1 ) {
    return legal_moves.front();
  }

  if ( legal_moves.size() == 2 ) {
    // zawsze atakujemy jeśli jest wybór między atakiem a czekaniem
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
  const bool root_attacker = isAttackerTurn( state_battle.viewBattle() );
  MCTSNode root{ nullptr, game::state::transition::UserCommand{ game::state::transition::None{} }, root_attacker };
  root.setMoves( std::move( legal_moves ), root_attacker );

  std::pair<MCTSAlgorithm::MCTSNode*, bool> current = std::make_pair( nullptr, false );
  double value = NAN;
  std::shared_ptr<Battle> base_battle = state_battle.getBattle()->copy();
  game::StateBattle sim_state( *base_battle );
  double initial_attacker_strength = armyStrength( *base_battle->getAttacker() );
  double initial_defender_strength = armyStrength( *base_battle->getDefender() );
  int iter = 0;
  while ( ( ( ITER_COUNT_TO_CHECK_TIME & iter++ ) != 0 ) || std::chrono::steady_clock::now() < deadline ) {
    sim_state.setBattle( *base_battle );
    auto [selected_node, is_terminal] = root.selection( sim_state );
    current = is_terminal ? std::pair{ selected_node, true } : selected_node->nodeExpansion( sim_state );
    if ( current.second ) {
      value = evaluateBattle( sim_state.viewBattle(), initial_attacker_strength, initial_defender_strength );
    } else {
      value = rollout( sim_state, initial_attacker_strength, initial_defender_strength );
    }
    current.first->backPropagate( value );
  }
  state_battle.setBattle( *base_battle );
  MCTSNode& best_child = root.getBestChild();
  root.printSearchStats( std::chrono::steady_clock::now() - start_time, best_child, max_rollout_size_ );
  return best_child.getMove();
}
