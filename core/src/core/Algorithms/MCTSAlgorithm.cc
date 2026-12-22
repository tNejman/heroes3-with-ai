#include "core/Algorithms/MCTSAlgorithm.h"

#include <sys/types.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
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
constexpr inline double CP_CONSTANT = std::numbers::sqrt2;
#include <cassert>
#include <vector>

// MCTSAlgorithm::MCTSAlgorithm( std::chrono::milliseconds time_limit, MCTSNode base_node ) noexcept
//     : time_limit_( time_limit ), base_node_( std::move( base_node ) ) {};

namespace{
  //helper
   bool isAttackerTurn( const Battle& battle ) noexcept {
    const UnitStack* active = battle.getUnitInAction();
    if ( active == nullptr ) {
      return false;
    }
    return std::ranges::any_of(
        battle.getAttackingArmy(),
        [active]( const auto& u ) { return &u.get() == active; } );
  }
  
}

MCTSAlgorithm::MCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker) noexcept
    : time_limit_( time_limit ), base_node_( nullptr, UserCommand{None{}}, moved_by_attacker) {};

MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode& parent, const UserCommand& move ) noexcept
    : parent_( &parent ), move_( move ) {};
MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode* parent, const UserCommand& move, bool moved_by_attacker ) noexcept
    : parent_( parent ), moved_by_attacker_( moved_by_attacker ), move_( move ) {}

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
  int best_visited = 0;
  int tmp_visited = 0;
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

void MCTSAlgorithm::MCTSNode::setMoves( const std::vector<UserCommand>& moves, bool moved_by_attacker ) {
  this->children_.reserve( this->children_.size() + moves.size() );
  for ( const auto& move : moves ) {
    this->children_.emplace_back( *this, move, moved_by_attacker );
  }
}
void MCTSAlgorithm::MCTSNode::setMoves( std::vector<UserCommand>&& moves, bool moved_by_attacker ) {
  this->children_.reserve( this->children_.size() + moves.size() );
  for ( const auto& move : std::move( moves ) ) {
    this->children_.emplace_back( *this, move , moved_by_attacker);
  }
}

double MCTSAlgorithm::MCTSNode::uctValue() const noexcept {
  assert( parent_ );
  // first time
  if ( visits_ == 0 ) {
    return INF_SCORE;  // pick instantly
  }
  return ( score_ / static_cast<double>( visits_ ) )
         + ( CP_CONSTANT * sqrt( std::log( parent_->visits_ ) / visits_ ) );
}

std::pair<MCTSAlgorithm::MCTSNode*, bool> MCTSAlgorithm::MCTSNode::selection(game::StateBattle& state_battle) noexcept {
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
    auto state = state_battle.applyCommand(current->getMove(), true);
    if(std::holds_alternative<game::PopState>( state )){
      return std::make_pair(current, true);
    }
  }
  return std::make_pair(current, false);
}

std::pair<MCTSAlgorithm::MCTSNode*, bool> MCTSAlgorithm::MCTSNode::nodeExpansion( game::StateBattle& state_battle ) {
  err::passCondOrAbort( children_.empty() );
  if (state_battle.viewBattle().isFinished()) 
  {
    return std::make_pair(this, true);
  }
  if ( visits_ != 0 ) {
    const bool attacker_moves = isAttackerTurn( state_battle.viewBattle() );
    this->setMoves( state_battle.legalCommands(), attacker_moves );
  }
  if ( children_.empty() ) {
    return std::make_pair(this, false);
  }
  auto state =  state_battle.applyCommand(children_.front().move_, true);
  if(std::holds_alternative<game::PopState>( state )){
      return std::make_pair(&children_.front(), true);
    }
  return std::make_pair(&children_.front(),false);
}

double MCTSAlgorithm::MCTSNode::rollout( game::StateBattle& state_battle, Battle& initial_battle ) noexcept {
  //@TODO add true rollout policy
  constexpr int ITER_COUNT_TO_CHECK_TIME = 127;
  constexpr double NORMALIZATION_CONST = 0.5;
  constexpr double WIN_CONST = 0.5;
  constexpr double NORMALIZATION_FACTOR = 0.5;

  auto army_strength = []( const auto& army ) {
    return std::accumulate(
        army.begin(), army.end(), 0.0, []( double total, const UnitStack& unit ) {
          return total + (unit.getSize()  *  unit.getData().fight_value_ );
        } );
  };

  const double attacker_strength = army_strength( initial_battle.getAttackingArmy() );
  const double defender_strength = army_strength( initial_battle.getDefendingArmy() );

  int iters = 0;
  game::StateTransition state_transition = None{};
  while ( !std::holds_alternative<game::PopState>( state_transition ) && iters++ < ITER_COUNT_TO_CHECK_TIME ) {
    state_transition = state_battle.applyCommand( randomElement( state_battle.legalCommands() ), true );
  }

  const Battle& final_battle = state_battle.viewBattle();
  const auto state = final_battle.getState();

  const double att_ratio = ( state == battle::State::WIN_DEFENDER )
                               ? 0.0
                               : army_strength( final_battle.getAttackingArmy() ) / attacker_strength;
  const double def_ratio = ( state == battle::State::WIN_ATTACKER )
                               ? 0.0
                               : army_strength( final_battle.getDefendingArmy() ) / defender_strength;

  return ((NORMALIZATION_CONST + ( ( att_ratio - def_ratio ) * NORMALIZATION_FACTOR )) * (1-WIN_CONST)) 
          + ((((state == battle::State::WIN_ATTACKER) * NORMALIZATION_FACTOR)
          - ((state == battle::State::WIN_DEFENDER ) * NORMALIZATION_FACTOR)
          + 0.5) * WIN_CONST);
}

void MCTSAlgorithm::MCTSNode::backPropagate( double value ) noexcept {
  MCTSNode* current = this;
  while ( current != nullptr ) {
    current->score_ += current->moved_by_attacker_ ? value : ( 1.0 - value );
    current->visits_++;
    current = current->parent_;
  }
}

UserCommand MCTSAlgorithm::getBestMove( game::StateBattle& state_battle ) {
  // constexpr static int ITER_COUNT_TO_CHECK_TIME = 127;
  const auto deadline = std::chrono::steady_clock::now() + time_limit_;
  auto legal_moves = state_battle.legalCommands();
  if ( legal_moves.empty() ) {
    return UserCommand{None{}};
  }
  if ( legal_moves.size() == 1 ) {
    return legal_moves.front();
  }

  const bool root_attacker = isAttackerTurn( state_battle.viewBattle() );
  MCTSNode root{ nullptr, UserCommand{ None{} }, root_attacker };
  root.setMoves( std::move( legal_moves ), root_attacker );

  std::pair<MCTSAlgorithm::MCTSNode*, bool> current = std::make_pair(nullptr,false);
  double value = NAN;
  std::shared_ptr<Battle> base_battle = state_battle.getBattle()->copy();

  while ( std::chrono::steady_clock::now() < deadline) {
    state_battle.setBattle( *base_battle );
    auto [selected_node, is_terminal] = root.selection( state_battle );
    current = is_terminal
              ? std::pair{ selected_node, true }
              : selected_node->nodeExpansion( state_battle );
    if ( current.second ) {
      value = ( state_battle.viewBattle().getState() == battle::State::WIN_ATTACKER ) ? 1 : 0;
    } else {
      value = MCTSNode::rollout( state_battle, *base_battle );
    }
    current.first->backPropagate( value );

  }
  state_battle.setBattle(*base_battle);
  return root.getMostVisitedChild().getMove();
}
