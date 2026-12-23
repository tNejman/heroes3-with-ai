#pragma once

#include <variant>

#include <engine/model/IGame/Coords.h>

#include <aux/IsNestedVariant.hpp>
#include <aux/IsVariantMember.hpp>

namespace game::state::transition {

/* === WORLD MAP === */
struct MoveCharacter {
  CoordPair source_;
  CoordPair destination_;
};

struct EndTurn {};

using WorldMapCommand = std::variant<MoveCharacter, EndTurn>;

/* === TOWN === */

using TownCommand = std::variant<std::monostate>;

/* === BATTLE === */

// struct MoveStack {
//   CoordPair destination;
// };
// struct AttackStack {
//   CoordPair destination;
// };
// struct Wait {};
// struct Defend {};

// using BattleCommand = std::variant<MoveStack, AttackStack, Wait, Defend>;

struct BattleCommand {
  enum class Action : char { MOVE, ATTACK, WAIT, DEFEND } action_;

  CoordPair destination_;
};

constexpr bool operator==( const BattleCommand& one, const BattleCommand& other ) noexcept {
  // operator defined outside of struct to keep it's aggregate property
  return one.action_ == other.action_ && one.destination_ == other.destination_;
}

/* === GAME === */

struct SwitchCharacter {};

using StateIndependentCommand = std::variant<SwitchCharacter>;

/* === GENERAL WRAPPER === */

using None = std::monostate;

struct UserCommand {
  // this whole shenenigan is because std::variant cannot be forward declared in C++
  // but in this project UserCommand is forward declared by engine and implemented by the user

  using V = std::variant<WorldMapCommand, TownCommand, BattleCommand, StateIndependentCommand, None>;
  V command_;

  template <typename T>
  requires( VariantMember<T, V> || member_of_nested_variant<T, V> )
  UserCommand( T opt ) : command_( opt ) {
  }
};

}  // namespace game::state::transition
