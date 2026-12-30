#pragma once
// Autor: Tomasz Naszkowski
/* Zawartość klasy UnitStack:
  - Klasa jest obiektem reprezentującym oddział jednostki w grze. Posiada informacje o jednostce oraz jej ilości.
*/

#include <functional>

#include <engine/model/IGame/Coords.h>

#include <aux/Err.hpp>

#include "core/Battle/TileObject.hpp"
#include "core/Unit/UnitsLib.h"

class UnitStack : public TileObject {
 private:
  static constexpr int DEFAULT_UNIT_STACK_MORALE = 0;
  static constexpr int DEFAULT_UNIT_STACK_LUCK = 0;

  std::reference_wrapper<const UnitData> data_;
  int morale_ = DEFAULT_UNIT_STACK_MORALE;
  int luck_ = DEFAULT_UNIT_STACK_LUCK;
  int size_;
  int current_health_;
  int remaining_counter_attacks_;
  CoordPair coords_in_battle_;

 public:
  constexpr UnitStack( UnitTypeV type, int size ) noexcept;
  [[nodiscard]] const UnitData& getData() const noexcept;

  [[nodiscard]] int getMorale() const noexcept;
  void setMorale( int new_morale ) noexcept;
  [[nodiscard]] int getLuck() const noexcept;
  void setLuck( int new_luck ) noexcept;
  [[nodiscard]] int getSize() const noexcept;

  [[nodiscard]] int getHealthPool() const noexcept;
  void modifyCurrentHealth( int health_diff ) noexcept;

  [[nodiscard]] bool isAlive() const noexcept;

  [[nodiscard]] int getRemainingCounterAttacks() const noexcept;
  [[nodiscard]] bool canCounterAttack() const noexcept;
  void consumeCounterAttack() noexcept;
  void resetCounterAttacks() noexcept;

  void setCoordsInBattle( CoordPair new_coords ) noexcept;
  [[nodiscard]] CoordPair getCoordsInBattle() const noexcept;

  [[nodiscard]] UnitStack* asUnit() noexcept override;

  [[nodiscard]] double getEffectiveFightValue() const noexcept;
};

/* ===== @IMPL ===== */

// apparently constexpr must live in header
constexpr UnitStack::UnitStack( UnitTypeV type, int size ) noexcept
    : TileObject( false ),
      data_( getUnitDataFromType( type ) ),
      size_( size ),
      current_health_( data_.get().health_ ),
      remaining_counter_attacks_( data_.get().counter_attack_ ),
      coords_in_battle_( 0, 0 ) {
  err::passCondOrAbort( size > 0 );
};