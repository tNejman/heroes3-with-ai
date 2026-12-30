#include "core/Battle/Battle.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include <math.h>

#include <engine/model/IGame/Coords.h>
#include <engine/model/IGraphics/Visitor.h>

#include <aux/Err.hpp>
#include <aux/_NotImplementedException.hpp>

#include "core/Battle/BattleField.h"
#include "core/Battle/Tile.h"
#include "core/Character/Army.h"
#include "core/Character/Character.h"
#include "core/Exceptions/UnknownStateException.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "core/Unit/UnitsLib.h"

void Battle::setAttackingArmy() {
  auto& party = attacker_->army().getParty();
  for ( int i = 0; i < character::MAX_PARTY_SIZE; ++i ) {
    auto& maybe_unit = party[static_cast<size_t>( i )];
    if ( !maybe_unit ) {
      continue;
    }
    auto& stack = *maybe_unit;
    CoordPair coords_in_battle = ( i < 3 )    ? CoordPair{ 0, i * 2 }
                                 : ( i == 3 ) ? CoordPair{ 0, 5 }
                                              : CoordPair{ 0, ( ( i - 4 ) * 2 ) + 6 };
    battlefield_->getTileByProxy( coords_in_battle )->setObject( stack );
    stack.setCoordsInBattle( coords_in_battle );
  }
}

void Battle::setDefendingArmy() {
  auto& party = defender_->army().getParty();
  for ( int i = 0; i < character::MAX_PARTY_SIZE; ++i ) {
    auto& maybe_unit = party[static_cast<size_t>( i )];
    if ( !maybe_unit ) {
      continue;
    }
    auto& stack = *maybe_unit;
    CoordPair coords_in_battle = ( i < 3 )    ? CoordPair( 14, i * 2 )
                                 : ( i == 3 ) ? CoordPair( 14, 5 )
                                              : CoordPair( 14, ( ( i - 4 ) * 2 ) + 6 );

    battlefield_->getTileByProxy( coords_in_battle )->setObject( stack );
    stack.setCoordsInBattle( coords_in_battle );
  }
}

int Battle::setUnitInQueue( UnitStack& unit ) {
  int speed = unit.getData().speed_;
  if ( round_queue_.empty() ) {
    round_queue_.emplace_back( unit );
    return 0;
  }
  for ( auto it = round_queue_.begin(); it != round_queue_.end(); ++it ) {
    if ( ( *it ).get().getData().speed_ < speed ) {
      round_queue_.insert( it, unit );
      return static_cast<int>( std::distance( round_queue_.begin(), it ) );
    }
  }
  round_queue_.emplace_back( unit );
  return static_cast<int>( round_queue_.size() - 1 );
}
void Battle::createObstacles() {
  // create obstacles on battlefield
  // std::vector<std::shared_ptr<Tile>> tiles = battlefield_->getTiles();
  // for ( auto& tile : tiles ) {
  //   if ( tile->getCoords().x_ % 2 == 0 && tile->getCoords().y_ % 2 == 0 ) {
  //     tile->setObject( std::make_shared<Obstacle>( "Obstacle" ) );
  //   }
  // }
  err::raise<NotImplementedException>();
}

void Battle::nextRound() {
  waited_in_round_.clear();
  for ( auto& unit : getUnitsInBattle() ) {
    unit.get().resetCounterAttacks();
    setUnitInQueue( unit );
  }
  ++round_counter_;
  attacker_threw_spell_ = false;
  defender_threw_spell_ = false;
}

[[nodiscard]] bool Battle::isMoveLegal(
    const game::state::transition::BattleCommand& command_in_question ) const noexcept {
  if ( state_ != battle::State::MOVING
       || command_in_question.action_ != game::state::transition::BattleCommand::Action::MOVE ) {
    return false;
  }
  return std::ranges::any_of( possible_moves_, [&]( const game::state::transition::UserCommand& available_command ) {
    return std::get<game::state::transition::BattleCommand>( available_command.command_ ) == command_in_question;
  } );
}
[[nodiscard]] bool Battle::isAttackLegal( const game::state::transition::BattleCommand& bc ) const noexcept {
  /**
   * @TODO
   * check ammo
   * check big units distance
   * check dead unit/obstacle
   */
  assert( unit_in_action_ != nullptr && "Battle::isAttackLegal -> battle.unit_in_action is nullptr" );
  if ( state_ != battle::State::ATTACKING || bc.action_ != game::state::transition::BattleCommand::Action::ATTACK ) {
    return false;
  }
  const auto* const target = getUnitFromCoords( bc.destination_ );
  if ( target == nullptr || isSameArmy( *unit_in_action_, *target ) ) {
    return false;
  }
  const bool is_ranged_unit = unit_in_action_->getData().is_range_;
  const bool next_to_defender = unit_in_action_->getCoordsInBattle().distanceFrom( bc.destination_ ) < 2;
  const bool is_unit_blocked = isUnitBlocked( *unit_in_action_ );

  return next_to_defender || ( is_ranged_unit && !is_unit_blocked && !unit_in_action_moved_ );
}
[[nodiscard]] bool Battle::isWaitLegal( const game::state::transition::BattleCommand& command ) const noexcept {
  if ( unit_in_action_ == nullptr || command.action_ != game::state::transition::BattleCommand::Action::WAIT ) {
    return false;
  }
  if ( command.destination_ != unit_in_action_->getCoordsInBattle() ) {
    return false;
  }
  if ( state_ == battle::State::MOVING ) {
    return !hasUnitInActionWaited();
  }
  return state_ == battle::State::ATTACKING;
}

[[nodiscard]] bool Battle::areUnitsAdjacent( const UnitStack& a, const UnitStack& b ) const noexcept {
  const auto neighbours = battlefield_->getTileNeighbours( a.getCoordsInBattle() );
  return std::ranges::any_of( neighbours, [&]( const std::shared_ptr<Tile>& tile ) {
    if ( !tile ) {
      return false;
    }
    auto* const object = tile->getObject();
    return object != nullptr && object->asUnit() == std::addressof( b );
  } );
}

[[nodiscard]] bool Battle::canUnitCounterAttack( const UnitStack& attacker, const UnitStack& defender ) const noexcept {
  return !isFinished() && attacker.isAlive() && defender.isAlive() && areUnitsAdjacent( attacker, defender )
         && defender.canCounterAttack() && !attacker.getData().ignores_retaliation_;
}

battle::StrikeResult Battle::resolveStrike( UnitStack& attacker, UnitStack& defender, bool deterministic ) {
  assert( !isSameArmy( attacker, defender ) );
  const auto attacking_army = getAttackingArmy();
  assert( !attacking_army.empty() );
  const bool attacker_is_hero_att = isSameArmy( attacker, attacking_army.front() );
  const auto& atk_hero = attacker_is_hero_att ? attacker_ : defender_;
  const auto& def_hero = attacker_is_hero_att ? defender_ : attacker_;

  const auto& attacker_unit = attacker.getData();
  const auto& defender_unit = defender.getData();
  double luck_bonus = 0;
  if ( !deterministic ) {
    const int effective_luck = std::clamp( attacker.getLuck(), 0, 3 );
    const bool is_lucky = ( std::rand() % 24 ) < effective_luck;
    luck_bonus = is_lucky ? 1.0 : 0.0;
  }

  const int attack_defense = attacker_unit.attack_ + atk_hero->stats().getPrimarySkills().attack_
                             - defender_unit.defense_ - def_hero->stats().getPrimarySkills().defense_;
  const int positive_attack = std::min( 60, std::max( 0, attack_defense ) );
  const int positive_defense = std::min( 28, std::max( 0, -attack_defense ) );

  const int min_damage = attacker_unit.min_damage_ * attacker.getSize();
  const int max_damage = attacker_unit.max_damage_ * attacker.getSize();
  const int attacker_dmg = deterministic ? ( ( min_damage + max_damage + 1 ) / 2 )
                                         : ( min_damage + ( std::rand() % ( max_damage - min_damage + 1 ) ) );

  // dmg = base DMG * size * (1+0.05*(attack-defense)) * (1-0.025*(defense-attack)) * luck_multiplier
  double dmg = static_cast<double>( attacker_dmg )
               * ( 1.0 + ( 0.05 * static_cast<double>( positive_attack ) ) + luck_bonus )
               * ( 1.0 - ( 0.025 * static_cast<double>( positive_defense ) ) );
  const int dmg_rounded = static_cast<int>( dmg );
  defender.modifyCurrentHealth( dmg_rounded );
  if ( !defender.isAlive() ) {
    return killUnit( defender ) ? battle::StrikeResult::BATTLE_FINISHED : battle::StrikeResult::TARGET_DIED;
  }
  return battle::StrikeResult::TARGET_SURVIVED;
}

/* === @PUBLIC === */

Battle::Battle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background )
    : state_( battle::State::MOVING ),
      battlefield_( std::make_shared<BattleField>( background ) ),
      attacker_( std::move( attacker ) ),
      defender_( std::move( defender ) ),
      attacker_threw_spell_( false ),
      defender_threw_spell_( false ) {
  round_queue_.reserve( static_cast<size_t>( character::MAX_PARTY_SIZE ) * 2 );
  waited_in_round_.reserve( static_cast<size_t>( character::MAX_PARTY_SIZE ) * 2 );
  setAttackingArmy();
  setDefendingArmy();
  nextUnit();
  assert( attacker_.get() != defender_.get() );
};

Battle::Battle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background,
                bool is_minimax )
    : Battle( std::move( attacker ), std::move( defender ), background ) {
  is_minimax_ = is_minimax;
}

battle::State Battle::getState() const {
  return state_;
}

bool Battle::setUnit( UnitStack& unit_stack, CoordPair new_coords ) {
  std::shared_ptr<Tile> new_tile = battlefield_->getTileByProxy( new_coords );
  if ( new_tile == nullptr ) {
    return false;
  }
  new_tile->setObject( unit_stack );
  unit_stack.setCoordsInBattle( new_coords );
  return true;
}

bool Battle::killUnit( UnitStack& unit_stack_to_kill ) {
  bool attacker = attacker_->army().containsInParty( unit_stack_to_kill );

  std::shared_ptr<Character> character = attacker ? attacker_ : defender_;

  std::for_each(
      character->army().getParty().begin(), character->army().getParty().end(), [&]( std::optional<UnitStack>& unit ) {
        if ( unit && &*unit == &unit_stack_to_kill )  // compare addresses, must kill the
                                                      // exactly same unit
        {
          // Remove the unit from the round_queue_
          getBattlefield()->getTileByProxy( unit_stack_to_kill.getCoordsInBattle() )->resetObject();
          std::erase_if( round_queue_, [target = std::addressof( unit_stack_to_kill )]( const UnitStack& ref ) {
            return std::addressof( ref ) == target;
          } );
          std::erase_if( waited_in_round_, [target = std::addressof( unit_stack_to_kill )]( const UnitStack& ref ) {
            return std::addressof( ref ) == target;
          } );
          if ( unit_in_action_ == std::addressof( unit_stack_to_kill ) ) {
            unit_in_action_ = nullptr;
          }
          unit.reset();
        }
      } );
  if ( getAttackingArmy().empty() ) {
    setBattleState( battle::State::WIN_DEFENDER );
    return true;
  }
  if ( getDefendingArmy().empty() ) {
    setBattleState( battle::State::WIN_ATTACKER );
    return true;
  }
  return false;
}

void Battle::setBattleState( battle::State state ) {
  state_ = state;
}

bool Battle::move( UnitStack& unit_stack, CoordPair new_coords ) {
  if ( !battlefield_ ) {
    err::raise<UnknownStateException>( "expected battlefield_ to be initialized but is nullptr" );
  }
  CoordPair old_coords = unit_stack.getCoordsInBattle();

  auto& unit_stack_tmp = unit_stack;
  auto old_tile = battlefield_->getTileByProxy( old_coords );
  auto new_tile = battlefield_->getTileByProxy( new_coords );
  if ( old_coords == new_coords ) {
    return true;
  }
  old_tile->resetObject();
  new_tile->setObject( unit_stack_tmp );

  unit_stack.setCoordsInBattle( new_coords );
  if ( &unit_stack == unit_in_action_ && old_coords != new_coords ) {
    unit_in_action_moved_ = true;
  }
  return true;
}

bool Battle::attack( UnitStack& attacker, UnitStack& defender ) {
  assert( !isSameArmy( attacker, defender ) );
  const battle::StrikeResult strike_result = resolveStrike( attacker, defender, false );
  if ( strike_result == battle::StrikeResult::BATTLE_FINISHED ) {
    return true;
  }
  if ( strike_result == battle::StrikeResult::TARGET_SURVIVED && canUnitCounterAttack( attacker, defender ) ) {
    defender.consumeCounterAttack();
    return resolveStrike( defender, attacker, false ) == battle::StrikeResult::BATTLE_FINISHED;
  }
  return false;
}

bool Battle::deterministicAttack( UnitStack& attacker, UnitStack& defender ) {
  assert( !isSameArmy( attacker, defender ) );
  const battle::StrikeResult strike_result = resolveStrike( attacker, defender, true );
  if ( strike_result == battle::StrikeResult::BATTLE_FINISHED ) {
    return true;
  }
  if ( strike_result == battle::StrikeResult::TARGET_SURVIVED && canUnitCounterAttack( attacker, defender ) ) {
    defender.consumeCounterAttack();
    return resolveStrike( defender, attacker, true ) == battle::StrikeResult::BATTLE_FINISHED;
  }
  return false;
}

[[nodiscard]] bool Battle::isUnitBlocked( const UnitStack& stack ) const noexcept {
  const auto neighbours = battlefield_->getTileNeighbours( stack.getCoordsInBattle() );
  // find one with unit on it
  const auto it = std::ranges::find_if( neighbours, [&]( const std::shared_ptr<Tile>& tile ) {
    if ( !tile ) {
      return false;
    }
    auto* const object = tile->getObject();
    if ( !object ) {
      return false;
    }
    return object->asUnit() != nullptr && !isSameArmy( *object->asUnit(), stack );
  } );
  return it != neighbours.end();
}

[[nodiscard]] bool Battle::isLegalCommand( const game::state::transition::BattleCommand& command ) const noexcept {
  if ( command.action_ == game::state::transition::BattleCommand::Action::WAIT ) {
    return isWaitLegal( command );
  }
  switch ( state_ ) {
    case battle::State::ATTACKING: return isAttackLegal( command );
    case battle::State::MOVING: return isMoveLegal( command );
    case battle::State::WAITING: return isWaitLegal( command );
    // case battle::State::DEFENDING: return false;
    default: assert( false && "Battle::isLegalCommand -> reached unknown state" ); return false;
  }
}

std::shared_ptr<BattleField> Battle::getBattlefield() const noexcept {
  return battlefield_;
}

std::shared_ptr<BattleField> Battle::getBattlefield() noexcept {
  return battlefield_;
}

std::shared_ptr<Character> Battle::getAttacker() const {
  return attacker_;
}

std::shared_ptr<Character> Battle::getDefender() const {
  return defender_;
}

int Battle::getRoundCounter() const {
  return round_counter_;
}

const UnitStack* Battle::getUnitFromCoords( CoordPair coords ) const noexcept {
  auto* maybe_object = battlefield_->getTileByProxy( coords )->getObject();
  return ( maybe_object == nullptr ) ? nullptr : maybe_object->asUnit();
}
UnitStack* Battle::getUnitFromCoords( CoordPair coords ) noexcept {
  auto* maybe_object = battlefield_->getTileByProxy( coords )->getObject();
  return ( maybe_object == nullptr ) ? nullptr : maybe_object->asUnit();
}

bool Battle::hasAttackerThrownSpell() const {
  return attacker_threw_spell_;
}

bool Battle::hasDefenderThrownSpell() const {
  return defender_threw_spell_;
}

bool Battle::hasUnitInActionMoved() const noexcept {
  return unit_in_action_moved_;
}

bool Battle::hasUnitWaited( const UnitStack& unit ) const noexcept {
  return std::ranges::any_of( waited_in_round_, [target = std::addressof( unit )]( const UnitStack& ref ) {
    return std::addressof( ref ) == target;
  } );
}

bool Battle::hasUnitInActionWaited() const noexcept {
  return unit_in_action_ != nullptr && hasUnitWaited( *unit_in_action_ );
}

bool Battle::waitUnitInAction() noexcept {
  if ( unit_in_action_ == nullptr || state_ != battle::State::MOVING || hasUnitInActionWaited() ) {
    return false;
  }
  auto it = round_queue_.begin();
  while ( it != round_queue_.end() && !hasUnitWaited( it->get() ) ) {
    ++it;
  }
  const int speed = unit_in_action_->getData().speed_;
  while ( it != round_queue_.end() && it->get().getData().speed_ < speed ) {
    ++it;
  }
  waited_in_round_.emplace_back( *unit_in_action_ );
  round_queue_.insert( it, *unit_in_action_ );
  nextUnit();
  return true;
}

void Battle::nextUnit() {
  if ( round_queue_.empty() ) {
    nextRound();
  }
  unit_in_action_ = &( round_queue_.front().get() );
  round_queue_.erase( round_queue_.begin() );
  unit_in_action_moved_ = false;
}

std::vector<std::reference_wrapper<UnitStack>> Battle::getAttackingArmy() const {
  std::vector<std::reference_wrapper<UnitStack>> attacking_army;
  for ( auto& unit_stack : attacker_->army().getParty() ) {
    if ( unit_stack ) {
      attacking_army.emplace_back( *unit_stack );
    }
  }
  return attacking_army;
}

std::vector<std::reference_wrapper<UnitStack>> Battle::getDefendingArmy() const {
  std::vector<std::reference_wrapper<UnitStack>> defending_army;
  for ( auto& unit_stack : defender_->army().getParty() ) {
    if ( unit_stack ) {
      defending_army.emplace_back( *unit_stack );
    }
  }
  return defending_army;
}

std::vector<std::reference_wrapper<UnitStack>> Battle::getUnitsInBattle() const {
  std::vector<std::reference_wrapper<UnitStack>> units_in_battle;
  units_in_battle.reserve( static_cast<size_t>( character::MAX_PARTY_SIZE ) * 2 );
  units_in_battle.append_range( getAttackingArmy() );
  units_in_battle.append_range( getDefendingArmy() );
  return units_in_battle;
}

std::vector<std::reference_wrapper<UnitStack>> Battle::getUnitsInBattleSortedToPrint() const {
  auto units_in_battle_sorted = getUnitsInBattle();
  std::ranges::sort( units_in_battle_sorted, []( const UnitStack& a, const UnitStack& b ) {
    if ( a.getCoordsInBattle().y_ == b.getCoordsInBattle().y_ ) {
      return a.getCoordsInBattle().x_ >= b.getCoordsInBattle().x_;
    }
    return a.getCoordsInBattle().y_ >= b.getCoordsInBattle().y_;
  } );
  return units_in_battle_sorted;
  // std::vector<std::reference_wrapper<UnitStack>> units_in_battle_sorted;
  // units_in_battle_sorted.reserve( static_cast<size_t>( MAX_PARTY_SIZE ) * 2
  // ); for ( const auto& row : battlefield_->getGrid() ) {
  //   for ( const auto& tile : row ) {
  //     if ( tile->getObject() != nullptr ) {
  //       if ( const auto* object = tile->getObject()->asUnit() ) {
  //         units_in_battle_sorted.push_back( object->stack_ );
  //       }
  //     }
  //   }
  // }
  // return units_in_battle_sorted;
}

// std::vector<UnitStackWC> Battle::getRoundQueue() const {
//   return round_queue_;
// }

const UnitStack* Battle::getUnitInAction() const noexcept {
  return unit_in_action_;
}

UnitStack* Battle::getUnitInAction() noexcept {
  return unit_in_action_;
}

std::vector<game::state::transition::UserCommand> Battle::getPossibleMoves() const noexcept {
  return possible_moves_;
}

void Battle::setPossibleMoves( std::vector<game::state::transition::UserCommand> possible_moves ) noexcept {
  std::ranges::for_each( possible_moves, []( const game::state::transition::UserCommand& uc ) {
    err::passCondOrAbort( std::holds_alternative<game::state::transition::BattleCommand>( uc.command_ ) );
  } );
  possible_moves_ = std::move( possible_moves );
}

bool Battle::isSameArmy( const UnitStack& unit1, const UnitStack& unit2 ) const {
  const auto attacking_army = getAttackingArmy();
  const auto defending_army = getDefendingArmy();

  auto is_unit_in_army = [&]( const std::vector<std::reference_wrapper<UnitStack>>& army, const UnitStack& stack ) {
    return std::ranges::find_if( army, [&]( const UnitStack& stack_in_army ) { return &stack_in_army == &stack; } )
           != army.end();
  };

  return ( is_unit_in_army( attacking_army, unit1 ) && is_unit_in_army( attacking_army, unit2 ) )
         || ( is_unit_in_army( defending_army, unit1 ) && is_unit_in_army( defending_army, unit2 ) );
}

bool Battle::isAIMove() const {
  if ( unit_in_action_ == nullptr ) {
    err::raise<UnknownStateException>( "unit in action is null" );
  }

  // there's at least 1 unit in each party because battle has not ended yet
  return ( isSameArmy( *unit_in_action_, attacker_->army().getPartyNonNullOnly()[0].get() ) && !attacker_->getIfUser() )
         || ( isSameArmy( *unit_in_action_, defender_->army().getPartyNonNullOnly()[0].get() )
              && !defender_->getIfUser() );
}

void Battle::forceUnplaceUnitStacks() {
  for ( int x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( int y = 0; y < MAP_HEIGHT_BF; ++y ) {
      auto tile = battlefield_->getTileByProxy( CoordPair( x, y ) );
      tile->resetObject();
    }
  }
  // for ( const auto& unit_stack : getAttackingArmy() ) {
  //   unit_stack->setCoordsInBattle( BATTLE_MAP_NOT_FOUND_COORDS );
  // }
  // for ( const auto& unit_stack : getDefendingArmy() ) {
  //   unit_stack->setCoordsInBattle( BATTLE_MAP_NOT_FOUND_COORDS );
  // }
}

void Battle::forcePlaceUnitStack( UnitStack& unit_stack, CoordPair new_coords ) {
  auto tile = battlefield_->getTileByProxy( new_coords );
  tile->setObject( unit_stack );
  unit_stack.setCoordsInBattle( new_coords );
}

[[nodiscard]] bool Battle::isFinished() const noexcept {
  return state_ == battle::State::WIN_ATTACKER || state_ == battle::State::WIN_DEFENDER;
}

std::shared_ptr<Battle> Battle::copy() {
  assert( this->attacker_ != nullptr );
  assert( this->defender_ != nullptr );
  auto attacker_copy = this->attacker_->copy();
  auto defender_copy = this->defender_->copy();
  std::shared_ptr<Battle> copy =
      std::make_shared<Battle>( attacker_copy, defender_copy, battlefield_->getBackground(), true );

  auto units_in_battle_old = this->getUnitsInBattle();
  auto units_in_battle_new = copy->getUnitsInBattle();
  assert( units_in_battle_old.size() == units_in_battle_new.size() );

  copy->forceUnplaceUnitStacks();
  copy->round_queue_.clear();

  for ( uint32_t i = 0; i < units_in_battle_new.size(); ++i ) {
    // new_coords from old units because old battle holds correct coordinates
    CoordPair new_coords = units_in_battle_old[i].get().getCoordsInBattle();
    UnitStack& unit_stack_new = units_in_battle_new[i];
    copy->forcePlaceUnitStack( unit_stack_new, new_coords );

    const UnitStack& unit_stack_old = units_in_battle_old[i];
    if ( &unit_stack_old == this->unit_in_action_ ) {
      copy->unit_in_action_ = &( unit_stack_new );
    }
  }
  copy->waited_in_round_.clear();

  for ( const auto& i : this->waited_in_round_ ) {
    for ( uint32_t j = 0; j < units_in_battle_old.size(); ++j ) {
      if ( &i.get() == &units_in_battle_old[j].get() ) {
        copy->waited_in_round_.push_back( units_in_battle_new[j] );
        break;
      }
    }
  }
  auto& round_queue_old = this->round_queue_;
  auto& round_queue_new = copy->round_queue_;

  for ( const auto& i : round_queue_old ) {
    for ( uint32_t j = 0; j < units_in_battle_old.size(); ++j ) {
      if ( &i.get() == &units_in_battle_old[j].get() ) {
        round_queue_new.push_back( units_in_battle_new[j] );
      }
    }
  }

  // Deep copy possible_moves_
  copy->possible_moves_.clear();
  // Copy primitive and enum members
  copy->round_counter_ = round_counter_;
  copy->attacker_threw_spell_ = attacker_threw_spell_;
  copy->defender_threw_spell_ = defender_threw_spell_;
  copy->unit_in_action_moved_ = unit_in_action_moved_;
  copy->state_ = state_;

  return copy;
}