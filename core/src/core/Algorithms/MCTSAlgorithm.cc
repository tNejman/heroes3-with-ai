#include "core/Algorithms/MCTSAlgorithm.h"

#include <sys/types.h>

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>
#include <variant>
#include <vector>

#include "core/Algorithms/RandomGenerator.hpp"
#include "core/Battle/Battle.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"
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
    if ( maybe_unit ) {
      total += static_cast<double>( maybe_unit->getSize() ) * static_cast<double>( maybe_unit->getData().fight_value_ );
    }
  }
  return total;
}

double evaluateBattle( const Battle& final_battle, double init_att_strength, double init_def_strength ) noexcept {
  constexpr double NORMALIZATION_CONST = 0.5;
  constexpr double WIN_CONST = 0.5;
  constexpr double NORMALIZATION_FACTOR = 0.5;

  const auto state = final_battle.getState();

  const double att_ratio =
      ( state == battle::State::WIN_DEFENDER ) ? 0.0 : armyStrength( *final_battle.getAttacker() ) / init_att_strength;
  const double def_ratio =
      ( state == battle::State::WIN_ATTACKER ) ? 0.0 : armyStrength( *final_battle.getDefender() ) / init_def_strength;

  return ( ( NORMALIZATION_CONST + ( ( att_ratio - def_ratio ) * NORMALIZATION_FACTOR ) ) * ( 1 - WIN_CONST ) )
         + ( ( ( ( state == battle::State::WIN_ATTACKER ) * NORMALIZATION_FACTOR )
               - ( ( state == battle::State::WIN_DEFENDER ) * NORMALIZATION_FACTOR ) + 0.5 )
             * WIN_CONST );
}
}  // namespace

MCTSAlgorithm::MCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker ) noexcept
    : time_limit_( time_limit ), base_node_( nullptr, UserCommand{ None{} }, moved_by_attacker ) {};

MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode& parent, const UserCommand& move ) noexcept
    : parent_( &parent ), move_( move ) {};
MCTSAlgorithm::MCTSNode::MCTSNode( MCTSNode* parent, const UserCommand& move, bool moved_by_attacker ) noexcept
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
const std::vector<MCTSAlgorithm::MCTSNode>& MCTSAlgorithm::MCTSNode::getChildren() const noexcept {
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
    this->children_.emplace_back( this, move, moved_by_attacker );
  }
}
void MCTSAlgorithm::MCTSNode::setMoves( std::vector<UserCommand>&& moves, bool moved_by_attacker ) {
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
    current = &current->getBestChild();
    auto state = state_battle.applyCommand( current->getMove(), true );
    if ( std::holds_alternative<game::PopState>( state ) ) {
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
  auto state = state_battle.applyCommand( children_.front().move_, true );
  if ( std::holds_alternative<game::PopState>( state ) ) {
    return std::make_pair( &randomElement( children_ ), true );
  }
  return std::make_pair( &children_.front(), false );
}

double MCTSAlgorithm::MCTSNode::rollout( game::StateBattle& state_battle, double initial_attack_army,
                                         double initial_defender_army ) noexcept {
  //@TODO add true rollout policy
  constexpr int ITER_COUNT_TO_CHECK_TIME = 127;

  int iters = 0;
  game::StateTransition state_transition = None{};
  while ( !std::holds_alternative<game::PopState>( state_transition ) && iters++ < ITER_COUNT_TO_CHECK_TIME ) {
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

UserCommand MCTSAlgorithm::getBestMove( game::StateBattle& state_battle ) {
  // constexpr static int ITER_COUNT_TO_CHECK_TIME = 127;
  const auto deadline = std::chrono::steady_clock::now() + time_limit_;
  auto legal_moves = state_battle.legalCommands();
  if ( legal_moves.empty() ) {
    return UserCommand{ None{} };
  }
  if ( legal_moves.size() == 1 ) {
    return legal_moves.front();
  }

  const bool root_attacker = isAttackerTurn( state_battle.viewBattle() );
  MCTSNode root{ nullptr, UserCommand{ None{} }, root_attacker };
  root.setMoves( std::move( legal_moves ), root_attacker );

  std::pair<MCTSAlgorithm::MCTSNode*, bool> current = std::make_pair( nullptr, false );
  double value = NAN;
  std::shared_ptr<Battle> base_battle = state_battle.getBattle()->copy();
  game::StateBattle sim_state( *base_battle );
  double initial_attacker_strength = armyStrength( *base_battle->getAttacker() );
  double initial_defender_strength = armyStrength( *base_battle->getDefender() );
  while ( std::chrono::steady_clock::now() < deadline ) {
    sim_state.setBattle( *base_battle );
    auto [selected_node, is_terminal] = root.selection( sim_state );
    current = is_terminal ? std::pair{ selected_node, true } : selected_node->nodeExpansion( sim_state );
    if ( current.second ) {
      value = evaluateBattle( sim_state.viewBattle(), initial_attacker_strength, initial_defender_strength );
    } else {
      value = MCTSNode::rollout( sim_state, initial_attacker_strength, initial_defender_strength );
    }
    current.first->backPropagate( value );
  }
  return root.getMostVisitedChild().getMove();
}
