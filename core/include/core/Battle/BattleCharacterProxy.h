#pragma once

#include <functional>

#include "core/Character/Army.h"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"

class BattleCharacterProxy {
 private:
  std::reference_wrapper<const Character> character_;
  character::Army army_;
  int current_mana_;

 public:
  BattleCharacterProxy() = delete;
  [[nodiscard]] BattleCharacterProxy( const Character& ) noexcept;

  [[nodiscard]] const Character& getCharacter() const noexcept;
  [[nodiscard]] const character::Army& army() const noexcept;
  [[nodiscard]] character::Army& army() noexcept;
  [[nodiscard]] const character::Stats& stats() const noexcept;
  [[nodiscard]] int getCurrentMana() const noexcept;
  [[nodiscard]] bool isUser() const noexcept;
};