#include "core/Battle/BattleCharacterProxy.h"

#include "core/Character/Army.h"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"

[[nodiscard]] BattleCharacterProxy::BattleCharacterProxy( const Character& original ) noexcept
    : character_( original ), army_( original.army() ), current_mana_( original.stats().getMana().current_mana_ ) {
}

[[nodiscard]] const Character& BattleCharacterProxy::getCharacter() const noexcept {
  return character_;
}

[[nodiscard]] const character::Army& BattleCharacterProxy::army() const noexcept {
  return army_;
}

[[nodiscard]] character::Army& BattleCharacterProxy::army() noexcept {
  return army_;
}

[[nodiscard]] const character::Stats& BattleCharacterProxy::stats() const noexcept {
  return character_.get().stats();
}

[[nodiscard]] int BattleCharacterProxy::getCurrentMana() const noexcept {
  return current_mana_;
}

[[nodiscard]] bool BattleCharacterProxy::isUser() const noexcept {
  return character_.get().isUser();
}
