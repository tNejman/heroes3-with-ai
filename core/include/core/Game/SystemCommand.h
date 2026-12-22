#pragma once

#include <variant>

#include <engine/model/IGame/Coords.h>

#include <aux/IsNestedVariant.hpp>
#include <aux/IsVariantMember.hpp>

namespace game::state::transition {

/* === WORLD MAP === */

struct MoveMapObject {
  CoordPair from_;
  CoordPair to_;
};

struct EraseTile {
  CoordPair desitnation_;
};

struct PlaceCharacter {
  int character_id_;
  CoordPair destination_;
};

using WorldMapSystemCommand = std::variant<MoveMapObject, EraseTile, PlaceCharacter>;

/* === TOWN === */

struct Placeholder {};  // TODO remove

using TownSystemCommand = std::variant<Placeholder, std::monostate>;

/* === BATTLE === */

using BattleSystemCommand = std::variant<std::monostate>;

/* === GENERAL WRAPPER === */

struct SystemCommand {
  // same as UserCommand
  using V = std::variant<WorldMapSystemCommand, TownSystemCommand, BattleSystemCommand>;
  V command_;

  template <typename T>
  requires( VariantMember<T, V> || member_of_nested_variant<T, V> )
  SystemCommand( T opt ) : command_( opt ) {
  }
};

}  // namespace game::state::transition