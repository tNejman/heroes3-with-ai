#include "core/Magic/SpellBook.h"

#include "core/Magic/Spell.h"

void SpellBook::learnSpell( Spell spell ) noexcept {
  spells_.push_back( spell );
}

SpellBook SpellBook::copy() const noexcept {
  SpellBook copy{};
  copy.spells_ = this->spells_;
  return copy;
}
