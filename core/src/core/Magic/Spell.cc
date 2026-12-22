#include "core/Magic/Spell.h"

#include "core/Magic/SpellLib.h"

[[nodiscard]] const spell::BaseData& Spell::getData() const noexcept {
  return data_.get();
}