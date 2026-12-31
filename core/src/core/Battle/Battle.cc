#include "core/Battle/Battle.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include <stdlib.h>

#include <engine/model/IGame/Coords.h>
#include <engine/model/IGraphics/Visitor.h>

#include <aux/Err.hpp>
#include <aux/IterConstTtoIterT.hpp>

#include "core/Battle/BattleCharacterProxy.h"
#include "core/Battle/BattleField.h"
#include "core/Battle/TileObject.hpp"
#include "core/Character/Army.h"
#include "core/Character/Character.h"
#include "core/Exceptions/UnknownStateException.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "core/Unit/UnitsLib.h"

void Battle::placeAttackingArmyOnGrid() noexcept {
  auto& party = attacker_.army().getParty();
  for ( int i = 0; i < character::MAX_PARTY_SIZE; ++i ) {
    auto& maybe_unit = party[static_cast<size_t>( i )];
    if ( !maybe_unit ) {
      continue;
    }
    auto& stack = *maybe_unit;
    CoordPair coords_in_battle = ( i < 3 )    ? CoordPair{ 0, i * 2 }
                                 : ( i == 3 ) ? CoordPair{ 0, 5 }
                                              : CoordPair{ 0, ( ( i - 4 ) * 2 ) + 6 };
    battlefield_.setObjectOnGrid( coords_in_battle, &stack );
    stack.setCoordsInBattle( coords_in_battle );
  }
}

void Battle::placeDefendingArmyOnGrid() noexcept {
  auto& party = defender_.army().getParty();
  for ( int i = 0; i < character::MAX_PARTY_SIZE; ++i ) {
    auto& maybe_unit = party[static_cast<size_t>( i )];
    if ( !maybe_unit ) {
      continue;
    }
    auto& stack = *maybe_unit;
    CoordPair coords_in_battle = ( i < 3 )    ? CoordPair( 14, i * 2 )
                                 : ( i == 3 ) ? CoordPair( 14, 5 )
                                              : CoordPair( 14, ( ( i - 4 ) * 2 ) + 6 );

    battlefield_.setObjectOnGrid( coords_in_battle, &stack );
    stack.setCoordsInBattle( coords_in_battle );
  }
}

int Battle::setUnitInQueue( UnitStack& unit ) noexcept {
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
// void Battle::createObstacles() {
// @TODO implement
//   // create obstacles on battlefield
//   // std::vector<std::shared_ptr<Tile>> tiles = battlefield_.getTiles();
//   // for ( auto& tile : tiles ) {
//   //   if ( tile->getCoords().x_ % 2 == 0 && tile->getCoords().y_ % 2 == 0 ) {
//   //     tile->setObject( std::make_shared<Obstacle>( "Obstacle" ) );
//   //   }
//   // }
//   err::raise<NotImplementedException>();
// }

void Battle::nextRound() {
  // std::vector<std::shared_ptr<UnitStack>> active;
  // active.reserve(units_in_battle_.size());
  for ( UnitStack& unit : getUnitsInBattle() ) {
    setUnitInQueue( unit );
  }
  ++round_counter_;
  attacker_threw_spell_ = false;
  defender_threw_spell_ = false;
}

[[nodiscard]] bool Battle::isMoveLegal(
    const game::state::transition::BattleCommand& command_in_question ) const noexcept {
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
  if ( state_ != battle::State::ATTACKING ) {
    return false;
  }
  const auto* const target = getUnitFromCoords( bc.destination_ );
  if ( target == nullptr || isSameArmy( *unit_in_action_, *target ) ) {
    return false;
  }
  const bool is_ranged_unit = unit_in_action_->getData().is_range_;
  const bool next_to_defender = unit_in_action_->getCoordsInBattle().distanceFrom( bc.destination_ ) < 2;
  const bool is_unit_blocked = isUnitBlocked( *unit_in_action_ );

  return next_to_defender || ( is_ranged_unit && !is_unit_blocked );
}
[[nodiscard]] bool Battle::isWaitLegal( const game::state::transition::BattleCommand& ) const noexcept {
  // TODO actually write logic
  return true;
}

/* === @PUBLIC === */

[[nodiscard]] Battle::Battle( const Battle& other ) noexcept
    : state_( other.state_ ),
      battlefield_( other.battlefield_ ),
      attacker_( other.attacker_ ),
      defender_( other.defender_ ),
      round_counter_( other.round_counter_ ),
      attacker_threw_spell_( other.attacker_threw_spell_ ),
      defender_threw_spell_( other.defender_threw_spell_ ),
      possible_moves_( other.possible_moves_ ),
      is_minimax_( other.is_minimax_ ) {
  const auto find_in_party = []( const UnitStack* original, const BattleCharacterProxy& from,
                                 BattleCharacterProxy& to ) -> UnitStack* {
    const auto& party_from = from.army().getParty();
    auto& party_to = to.army().getParty();
    for ( size_t i = 0; i < party_from.size(); ++i ) {
      if ( party_from[i] && std::addressof( *party_from[i] ) == original ) {
        return std::addressof( *party_to[i] );
      }
    }
    return nullptr;
  };
  const auto counterpart_of = [&]( const UnitStack* original ) -> UnitStack* {
    if ( auto* unit = find_in_party( original, other.attacker_, attacker_ ) ) {
      return unit;
    }
    return find_in_party( original, other.defender_, defender_ );
  };

  for ( const UnitStack& unit : getUnitsInBattle() ) {
    battlefield_.setObjectOnGrid( unit.getCoordsInBattle(), counterpart_of( &unit ) );
  }

  round_queue_.reserve( static_cast<size_t>( character::MAX_PARTY_SIZE ) * 2 );
  for ( const UnitStack& unit : other.round_queue_ ) {
    auto* counterpart = counterpart_of( &unit );
    err::passCondOrAbort( counterpart != nullptr, "queued unit is in neither army" );
    round_queue_.emplace_back( *counterpart );
  }
  unit_in_action_ = counterpart_of( other.unit_in_action_ );
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
[[nodiscard]] Battle::Battle( const Character& attacker, const Character& defender, Terrain background,
                              bool is_minimax ) noexcept
    : state_( battle::State::MOVING ),
      battlefield_( background ),
      attacker_( attacker ),
      defender_( defender ),
      attacker_threw_spell_( false ),
      defender_threw_spell_( false ),
      is_minimax_( is_minimax ) {
  round_queue_.reserve( static_cast<size_t>( character::MAX_PARTY_SIZE ) * 2 );
  placeAttackingArmyOnGrid();
  placeDefendingArmyOnGrid();
  nextUnit();
  err::passCondOrAbort( &attacker_.getCharacter() != &defender_.getCharacter(),
                        "Cannot start a battle with one Character against themselves" );
};

battle::State Battle::getState() const {
  return state_;
}

void Battle::setUnitOnBattleField( UnitStack& unit_stack, CoordPair new_coords ) noexcept {
  battlefield_.setObjectOnGrid( new_coords, &unit_stack );
  unit_stack.setCoordsInBattle( new_coords );
}

[[nodiscard]] bool Battle::killUnit( UnitStack& unit_stack_to_kill ) {
  bool attacker = isSameArmy( unit_stack_to_kill, getArmy( Side::ATTACKER )[0] );

  auto& character = ( attacker ) ? attacker_ : defender_;

  std::for_each(
      character.army().getParty().begin(), character.army().getParty().end(), [&]( std::optional<UnitStack>& unit ) {
        if ( unit && &*unit == &( unit_stack_to_kill ) )  // compare addresses, must kill the exactly same unit
        {
          battlefield_.resetObjectOnGrid( unit_stack_to_kill.getCoordsInBattle() );
          std::erase_if( round_queue_, [target = std::addressof( unit_stack_to_kill )]( const UnitStack& ref ) {
            return std::addressof( ref ) == target;
          } );
          unit.reset();
        }
      } );
  if ( getArmy( Side::ATTACKER ).empty() ) {
    setBattleState( battle::State::WIN_DEFENDER );
    return true;
  }
  if ( getArmy( Side::DEFENDER ).empty() ) {
    setBattleState( battle::State::WIN_ATTACKER );
    return true;
  }
  return false;
}

void Battle::setBattleState( battle::State state ) {
  state_ = state;
}

bool Battle::move( UnitStack& unit_stack, CoordPair new_coords ) {
  CoordPair old_coords = unit_stack.getCoordsInBattle();
  auto& unit_stack_tmp = unit_stack;
  battlefield_.resetObjectOnGrid( old_coords );
  battlefield_.setObjectOnGrid( new_coords, &unit_stack_tmp );
  unit_stack.setCoordsInBattle( new_coords );
  return true;
}

bool Battle::attack( UnitStack& attacker, UnitStack& defender ) {
  // in this attacker is the unit attacking not matter which champion attacked
  // who assertion checks if attacker and defender are in different armies
  auto attacking_army = getArmy( Side::ATTACKER );
  auto defending_army = getArmy( Side::DEFENDER );
  assert( !isSameArmy( attacker, defender ) );
  const auto& attacker_unit = attacker.getData();
  const auto& defender_unit = defender.getData();
  bool positive_luck = attacker.getLuck() > 0;
  bool luck = ( std::rand() % 100 ) < std::abs( attacker.getLuck() ) * 0.05 ? 1 : 0;
  double luck_multiplier = 1.0;
  if ( luck ) {
    if ( positive_luck ) {
      luck_multiplier = 2.0;
    } else {
      luck_multiplier = 0.5;
    }
  }
  int attack_defense = attacker_unit.attack_ + attacker_.stats().getPrimarySkills().attack_ - defender_unit.defense_
                       - defender_.stats().getPrimarySkills().defense_;
  int positive_attack = std::max( 0, attack_defense );
  positive_attack = std::min( 60, positive_attack );
  int positive_defense = std::max( 0, -attack_defense );
  positive_defense = std::min( 28, positive_defense );
  int min_damage = attacker_unit.min_damage_ * attacker.getSize();
  int max_damage = attacker_unit.max_damage_ * attacker.getSize();
  int attacker_dmg = min_damage + ( rand() % ( max_damage - min_damage + 1 ) );
  // dmg  = base DMG * size * (1+0.05*(attack-defense)) *
  // (1-0.025*(defense-attack)) * luck_multiplier
  double dmg = static_cast<double>( attacker_dmg ) * ( 1.0 + ( 0.05 * static_cast<double>( positive_attack ) ) )
               * ( 1.0 - ( 0.025 * static_cast<double>( positive_defense ) ) ) * luck_multiplier;
  int dmg_rounded = static_cast<int>( dmg );
  defender.modifyCurrentHealth( dmg_rounded );
  if ( !defender.isAlive() ) {
    return killUnit( defender );
  }
  return false;
}

[[nodiscard]] bool Battle::isUnitBlocked( const UnitStack& stack ) const noexcept {
  const auto neighbours = battlefield_.getNeighboursOf( stack.getCoordsInBattle() );
  // find one with unit on it
  const auto* const it = std::ranges::find_if( neighbours, [&]( const TileObject* tile_object ) {
    if ( tile_object == nullptr ) {
      return false;
    }
    return tile_object->asUnit() != nullptr && !isSameArmy( *tile_object->asUnit(), stack );
  } );
  return it != neighbours.end();
}

[[nodiscard]] bool Battle::isLegalCommand( const game::state::transition::BattleCommand& command ) const noexcept {
  if ( command.destination_ == unit_in_action_->getCoordsInBattle() ) {
    return isWaitLegal( command );
  }
  switch ( state_ ) {
    case battle::State::ATTACKING: return isAttackLegal( command );
    case battle::State::MOVING: return isMoveLegal( command );
    default: assert( false && "Battle::isLegalCommand -> reached unknown state" );
  }
}

[[nodiscard]] const BattleField& Battle::getBattlefield() const noexcept {
  return battlefield_;
}

[[nodiscard]] BattleField& Battle::getBattlefield() noexcept {
  return battlefield_;
}

[[nodiscard]] int Battle::getRoundCounter() const noexcept {
  return round_counter_;
}

[[nodiscard]] const UnitStack* Battle::getUnitFromCoords( CoordPair coords ) const noexcept {
  if ( const auto* maybe_object = battlefield_.getTileObjectFromCoords( coords ) ) {
    return maybe_object->asUnit();
  }
  return nullptr;
}

[[nodiscard]] UnitStack* Battle::getUnitFromCoords( CoordPair coords ) noexcept {
  if ( auto* maybe_object = battlefield_.getTileObjectFromCoords( coords ) ) {
    return maybe_object->asUnit();
  }
  return nullptr;
}

[[nodiscard]] bool Battle::hasCharacterThrownSpell( Side side ) const noexcept {
  switch ( side ) {
    case Side::ATTACKER: return attacker_threw_spell_;
    case Side::DEFENDER: return defender_threw_spell_;
  }
  err::abort();
}

void Battle::nextUnit() {
  if ( round_queue_.empty() ) {
    nextRound();
  }
  unit_in_action_ = &( round_queue_.front().get() );
  round_queue_.erase( round_queue_.begin() );
}

[[nodiscard]] const BattleCharacterProxy& Battle::getCharacterProxy( Side side ) const noexcept {
  switch ( side ) {
    case Side::ATTACKER: return attacker_;
    case Side::DEFENDER: return defender_;
  }

  err::abort();
}

[[nodiscard]] std::vector<std::reference_wrapper<const UnitStack>> Battle::getArmy( Side side ) const noexcept {
  std::vector<std::reference_wrapper<const UnitStack>> army;
  const auto& character_proxy = [&] -> const BattleCharacterProxy& {
    switch ( side ) {
      case Side::ATTACKER: return attacker_;
      case Side::DEFENDER: return defender_;
    }
    err::abort();
  }();

  return character_proxy.army().getPartyNonNullOnly();
}

[[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> Battle::getArmy( Side side ) noexcept {
  return vectorConstTrefToVectorTref( std::as_const( *this ).getArmy( side ) );
}

[[nodiscard]] std::vector<std::reference_wrapper<const UnitStack>> Battle::getUnitsInBattle() const noexcept {
  std::vector<std::reference_wrapper<const UnitStack>> units_in_battle;
  units_in_battle.reserve( static_cast<size_t>( character::MAX_PARTY_SIZE ) * 2 );
  units_in_battle.append_range( getArmy( Side::ATTACKER ) );
  units_in_battle.append_range( getArmy( Side::DEFENDER ) );
  return units_in_battle;
}

[[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> Battle::getUnitsInBattle() noexcept {
  return vectorConstTrefToVectorTref( std::as_const( *this ).getUnitsInBattle() );
}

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
  const auto attacking_army = getArmy( Side::ATTACKER );
  const auto defending_army = getArmy( Side::DEFENDER );

  auto is_unit_in_army = [&]( const std::vector<std::reference_wrapper<const UnitStack>>& army,
                              const UnitStack& stack ) {
    return std::ranges::find_if( army, [&]( const UnitStack& stack_in_army ) { return &stack_in_army == &stack; } )
           != army.end();
  };

  return ( is_unit_in_army( attacking_army, unit1 ) && is_unit_in_army( attacking_army, unit2 ) )
         || ( is_unit_in_army( defending_army, unit1 ) && is_unit_in_army( defending_army, unit2 ) );
}

[[nodiscard]] Battle::Side Battle::getUnitSide( const UnitStack& unit ) const noexcept {
  const auto attacker_army = getArmy( Side::ATTACKER );
  const auto attacker_it = std::ranges::find_if( attacker_army, [&]( const UnitStack& ref ) { return &ref == &unit; } );
  if ( attacker_it != attacker_army.end() ) {
    return Side::ATTACKER;
  }

  const auto defender_army = getArmy( Side::DEFENDER );
  const auto defender_it = std::ranges::find_if( defender_army, [&]( const UnitStack& ref ) { return &ref == &unit; } );
  if ( defender_it != defender_army.end() ) {
    return Side::DEFENDER;
  }

  err::abort( "neither army contains this unit" );
}

bool Battle::isAIMove() const {
  if ( unit_in_action_ == nullptr ) {
    err::raise<UnknownStateException>( "unit in action is null" );
  }

  // there's at least 1 unit in each party because battle has not ended yet
  return ( isSameArmy( *unit_in_action_, attacker_.army().getPartyNonNullOnly()[0].get() ) && !attacker_.isUser() )
         || ( isSameArmy( *unit_in_action_, defender_.army().getPartyNonNullOnly()[0].get() ) && !defender_.isUser() );
}

void Battle::forceUnplaceUnitStacks() {
  for ( const UnitStack& unit : getUnitsInBattle() ) {
    battlefield_.resetObjectOnGrid( unit.getCoordsInBattle() );
  }
}

void Battle::forcePlaceUnitStack( UnitStack& unit_stack, CoordPair new_coords ) {
  battlefield_.setObjectOnGrid( new_coords, &unit_stack );
  unit_stack.setCoordsInBattle( new_coords );
}

[[nodiscard]] bool Battle::isFinished() const noexcept {
  return state_ == battle::State::WIN_ATTACKER || state_ == battle::State::WIN_DEFENDER;
}