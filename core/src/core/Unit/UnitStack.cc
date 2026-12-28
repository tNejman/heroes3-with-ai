#include "core/Unit/UnitStack.h"

#include "core/Battle/TileObject.hpp"
#include "core/Unit/UnitsLib.h"
#include "engine/model/IGame/Coords.h"

[[nodiscard]] const UnitData& UnitStack::getData() const noexcept {
  return data_;
}

[[nodiscard]] int UnitStack::getMorale() const noexcept {
  return morale_;
}

void UnitStack::setMorale( int new_morale ) noexcept {
  morale_ = new_morale;
}

[[nodiscard]] int UnitStack::getLuck() const noexcept {
  return luck_;
}

void UnitStack::setLuck( int new_luck ) noexcept {
  luck_ = new_luck;
}

[[nodiscard]] int UnitStack::getSize() const noexcept {
  return size_;
}

[[nodiscard]] int UnitStack::getHealthPool() const noexcept {
  return current_health_ + ( data_.get().health_ * ( size_ - 1 ) );
}

void UnitStack::modifyCurrentHealth( int health_diff ) noexcept {
  const int unit_health = data_.get().health_;
  const int health_pool = current_health_ + ( unit_health * ( size_ - 1 ) );
  const int health_remaining = health_pool - health_diff;
  if ( health_remaining <= 0 ) {
    size_ = 0;
    current_health_ = 0;
    return;
  }
  size_ = ( health_remaining + unit_health - 1 ) / data_.get().health_;
  current_health_ = health_remaining - ( ( size_ - 1 ) * data_.get().health_ );
}

[[nodiscard]] bool UnitStack::isAlive() const noexcept {
  return current_health_ > 0;
}

[[nodiscard]] int UnitStack::getRemainingCounterAttacks() const noexcept {
  return remaining_counter_attacks_;
}

[[nodiscard]] bool UnitStack::canCounterAttack() const noexcept {
  return isAlive() && remaining_counter_attacks_ > 0;
}

void UnitStack::consumeCounterAttack() noexcept {
  if ( remaining_counter_attacks_ > 0 ) {
    --remaining_counter_attacks_;
  }
}

void UnitStack::resetCounterAttacks() noexcept {
  remaining_counter_attacks_ = data_.get().counter_attack_;
}

void UnitStack::setCoordsInBattle( CoordPair new_coords ) noexcept {
  coords_in_battle_ = new_coords;
}

[[nodiscard]] CoordPair UnitStack::getCoordsInBattle() const noexcept {
  return coords_in_battle_;
}

[[nodiscard]] UnitStack* UnitStack::asUnit() noexcept {
  return this;
}

// FactionType UnitStack::getFactionType() const {
//   return unit_->getFaction().lock()->getFactionType();
// };

[[nodiscard]] double UnitStack::getEffectiveFightValue() const noexcept {
  return data_.get().fight_value_
         * ( ( ( ( size_ - 1 ) * data_.get().health_ ) + current_health_ ) / ( size_ * data_.get().health_ ) );
}

// std::shared_ptr<UnitStack> UnitStack::copy() const {
//   std::shared_ptr<UnitStack> copy = std::make_shared<UnitStack>( this->unit_, this->size_ );
//   copy->coords_in_battle_ = this->coords_in_battle_;
//   copy->morale_ = this->morale_;
//   copy->luck_ = this->luck_;
//   copy->current_health_ = this->current_health_;
//   return copy;
// }