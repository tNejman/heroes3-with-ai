#include "core/Algorithms/MCTSAlgorithm.h"

#include <sys/types.h>

#include <chrono>
#include <cmath>
#include <numbers>
#include <numeric>
#include <utility>
#include <variant>
#include <vector>

#include "core/Algorithms/RandomGenerator.hpp"
#include "core/Battle/Battle.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"
#include "core/Unit/UnitStack.h"
constexpr inline double INF_SCORE = 1e9;
constexpr inline double CP_CONSTANT = 2 * ( 1 / std::numbers::sqrt2 );
#include <cassert>
#include <vector>

MCTSAlgorithm::MCTSAlgorithm( std::chrono::milliseconds time_limit, MCTSNode base_node ) noexcept
    : time_limit_( time_limit ), base_node_( std::move( base_node ) ) {};

MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode& parent, const UserCommand& move ) noexcept
    : parent_( &parent ), move_( move ) {};

std::vector<MCTSAlgorithm::MCTSNode> MCTSAlgorithm::MCTSNode::getChildren() const noexcept {
  return children_;
}
UserCommand MCTSAlgorithm::MCTSNode::getMove() const noexcept {
  return move_;
}
MCTSAlgorithm::MCTSNode& MCTSAlgorithm::MCTSNode::getBestChild() noexcept {
  double best_uct = NAN;
  double tmp_uct = NAN;
  MCTSNode* best_child = &children_.front();
  best_uct = 0.0;

  for ( auto& child : children_ ) {
    tmp_uct = child.uctValue();
    if ( tmp_uct > best_uct ) {
      best_child = &child;
      best_uct = tmp_uct;
    }
  }
  return *best_child;
}

MCTSAlgorithm::MCTSNode& MCTSAlgorithm::MCTSNode::getMostVisitedChild() noexcept {
  int best_visited = NAN;
  int tmp_visited = NAN;
  MCTSNode* best_child = &children_.front();
  best_visited = 0;

  for ( auto& child : children_ ) {
    tmp_visited = child.visits_;
    if ( tmp_visited > best_visited ) {
      best_child = &child;
      best_visited = tmp_visited;
    }
  }
  return *best_child;
}

void MCTSAlgorithm::MCTSNode::setMoves( const std::vector<UserCommand>& moves ) {
  this->children_.reserve( this->children_.size() + moves.size() );
  for ( const auto& move : moves ) {
    this->children_.emplace_back( *this, move );
  }
}
void MCTSAlgorithm::MCTSNode::setMoves( std::vector<UserCommand>&& moves ) {
  this->children_.reserve( this->children_.size() + moves.size() );
  for ( const auto& move : std::move( moves ) ) {
    this->children_.emplace_back( *this, move );
  }
}

double MCTSAlgorithm::MCTSNode::uctValue() const noexcept {
  assert( !parent_ );
  // first time
  if ( visits_ == 0 ) {
    return INF_SCORE;  // pick instantly
  }
  return ( score_ / static_cast<double>( visits_ ) )
         + ( CP_CONSTANT * sqrt( 2 * std::log( parent_->visits_ ) / visits_ ) );
}

MCTSAlgorithm::MCTSNode* MCTSAlgorithm::MCTSNode::selection() noexcept {
  MCTSNode* current = this;
  double best_uct = NAN;
  double tmp_uct = NAN;
  while ( !current->children_.empty() ) {
    MCTSNode* best_child = &current->children_.front();
    best_uct = 0.0;

    for ( auto& child : current->children_ ) {
      tmp_uct = child.uctValue();
      if ( tmp_uct > best_uct ) {
        best_child = &child;
        best_uct = tmp_uct;
        if ( best_uct == INF_SCORE ) {
          break;
        }
      }
    }
    current = best_child;
  }
  return current;
}

MCTSAlgorithm::MCTSNode* MCTSAlgorithm::MCTSNode::nodeExpansion( game::StateBattle& state_battle ) {
  err::passCondOrAbort( children_.empty() );
  if ( visits_ != 0 ) {
    this->setMoves( state_battle.legalCommands() );
  }
  if ( children_.empty() ) {
    return this;
  }
  return &children_.front();
}

double MCTSAlgorithm::MCTSNode::rollout( game::StateBattle& state_battle ) const noexcept {
  //@TODO add true rollout policy
  constexpr static int ITER_COUNT_TO_CHECK_TIME = 127;
  constexpr static double NORMALIZATION_CONST = 0.5;
  Battle* initial_battle = state_battle.getBattle();
  double attacker_strength =
      std::accumulate( initial_battle->getAttackingArmy().begin(), initial_battle->getAttackingArmy().end(), 0,
                       []( int total, const UnitStack& unit_stack ) {
                         return total + ( unit_stack.getSize() * unit_stack.getData().fight_value_ );
                       } );
  double defender_strength =
      std::accumulate( initial_battle->getDefendingArmy().begin(), initial_battle->getDefendingArmy().end(), 0,
                       []( int total, const UnitStack& unit_stack ) {
                         return total + ( unit_stack.getSize() * unit_stack.getData().fight_value_ );
                       } );
  int iters = 0;
  game::StateTransition state_transition = None{};
  while ( std::holds_alternative<game::PopState>( state_transition ) && ITER_COUNT_TO_CHECK_TIME > iters ) {
    iters++;
    // rollout
    state_transition = state_battle.applyCommand( randomElement( state_battle.legalCommands() ) );
  }

  // wartosc do propagacji
  if ( state_battle.viewBattle().getState() != battle::State::WIN_DEFENDER ) {
    double remaining_attacker_strength =
        std::accumulate( initial_battle->getAttackingArmy().begin(), initial_battle->getAttackingArmy().end(), 0,
                         []( int total, const UnitStack& unit_stack ) {
                           return total + ( unit_stack.getSize() * unit_stack.getData().fight_value_ );
                         } );
    return ( ( remaining_attacker_strength / attacker_strength ) / 2 ) + NORMALIZATION_CONST;
  }
  if ( state_battle.viewBattle().getState() != battle::State::WIN_ATTACKER ) {
    double remaining_defender_strength =
        std::accumulate( initial_battle->getDefendingArmy().begin(), initial_battle->getDefendingArmy().end(), 0,
                         []( int total, const UnitStack& unit_stack ) {
                           return total + ( unit_stack.getSize() * unit_stack.getData().fight_value_ );
                         } );
    return ( -( remaining_defender_strength / defender_strength ) / 2 ) + NORMALIZATION_CONST;
  }
  double remaining_attacker_strength =
      std::accumulate( initial_battle->getAttackingArmy().begin(), initial_battle->getAttackingArmy().end(), 0,
                       []( int total, const UnitStack& unit_stack ) {
                         return total + ( unit_stack.getSize() * unit_stack.getData().fight_value_ );
                       } );
  double remaining_defender_strength =
      std::accumulate( initial_battle->getDefendingArmy().begin(), initial_battle->getDefendingArmy().end(), 0,
                       []( int total, const UnitStack& unit_stack ) {
                         return total + ( unit_stack.getSize() * unit_stack.getData().fight_value_ );
                       } );
  return ( ( remaining_attacker_strength / attacker_strength ) / 2 )
         - ( ( remaining_defender_strength / defender_strength ) / 2 ) + NORMALIZATION_CONST;
}

void MCTSAlgorithm::MCTSNode::backPropagate( double value ) noexcept {
  MCTSNode* current = this;
  current->score_ += value;
  current->visits_++;
  while ( parent_ != nullptr ) {
    current = parent_;
    current->score_ += value;
    current->visits_++;
  }
}

UserCommand MCTSAlgorithm::getBestMove( game::StateBattle& state_battle ) {
  constexpr static int ITER_COUNT_TO_CHECK_TIME = 127;
  base_node_.setMoves( state_battle.legalCommands() );
  // start timer
  int iterations = 0;
  auto time_limit = time_limit_;
  auto start_time = std::chrono::steady_clock::now();
  MCTSNode* current = nullptr;
  double value = NAN;
  Battle base_battle = *state_battle.getBattle();
  state_battle.setBattle(base_battle);
  // every ITER_COUNT_TO_CHECK_TIME we check whether we are out of time
  while ( ( ( iterations++ & ITER_COUNT_TO_CHECK_TIME ) != 0 )
          || !( std::chrono::steady_clock::now() - start_time >= time_limit ) ) {
    current = base_node_.selection();
    current = current->nodeExpansion( state_battle );
    value = current->rollout( state_battle );
    current->backPropagate( value );
  }
  state_battle.setBattle(base_battle);
  return base_node_.getMostVisitedChild().getMove();
}
