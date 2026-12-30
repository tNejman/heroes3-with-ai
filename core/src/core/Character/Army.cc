#include "core/Character/Army.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <ranges>
#include <vector>

#include <aux/Err.hpp>

#include "core/Exceptions/NotEmptySlotException.hpp"
#include "core/Unit/UnitStack.h"

[[nodiscard]] int character::Army::getCurrentPartySize() const noexcept {
  return static_cast<int>(
      std::ranges::count_if( party_, []( const auto& maybe_unit ) { return maybe_unit != std::nullopt; } ) );
}

[[nodiscard]] const character::Army::Party& character::Army::getParty() const noexcept {
  return party_;
}
[[nodiscard]] character::Army::Party& character::Army::getParty() noexcept {
  return party_;
}

[[nodiscard]] std::vector<std::reference_wrapper<const UnitStack>> character::Army::getPartyNonNullOnly()
    const noexcept {
  return party_
         | std::views::filter( []( const auto& maybe_stack ) { return maybe_stack.has_value(); } )
         | std::views::transform(
             []( const auto& maybe_stack ) -> std::reference_wrapper<const UnitStack> { return *maybe_stack; } )
         | std::ranges::to<std::vector>();
}

[[nodiscard]] const std::optional<UnitStack>& character::Army::getPartyMember( PartySlot slot ) const noexcept {
  return party_[static_cast<size_t>( slot )];
}

UnitStack& character::Army::recruitUnitStack( const UnitStack& stack, PartySlot slot ) {
  if ( getPartyMember( slot ) ) {
    err::raise<NotEmptySlotException>( "" );
  }
  party_[static_cast<size_t>( slot )] = stack;
  return party_[static_cast<size_t>( slot )].value();
}

UnitStack& character::Army::recruitUnitStack( const UnitStack& stack ) {
  // NOLINTNEXTLINE(readability-qualified-auto)
  auto it = std::ranges::find_if( party_, []( const auto& pos ) { return pos == std::nullopt; } );
  if ( it == party_.end() ) {
    err::raise<NotEmptySlotException>();
  }
  return it->emplace( stack );
}

[[nodiscard]] bool character::Army::containsInParty( const UnitStack& stack ) const noexcept {
  return std::ranges::find_if( party_,
                               [&]( const std::optional<UnitStack>& maybe_unit_in_party ) {
                                 return maybe_unit_in_party.has_value() && &*maybe_unit_in_party == &stack;
                               } )
         != party_.end();
}

[[nodiscard]] character::Army character::Army::copy() const noexcept {
  character::Army army_copy{};
  army_copy.party_ = this->party_;
  army_copy.war_machines_ = this->war_machines_;

  return army_copy;
}
