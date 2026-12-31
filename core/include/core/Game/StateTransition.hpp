#pragma once

#include <variant>

#include <engine/model/IGame/Coords.h>

#include <aux/IsVariantMember.hpp>

#include "core/Battle/BattleCharacterProxy.h"
#include "core/Misc/ProjectLib.h"

namespace game::state::transition {

using NoTransition = std::monostate;

struct PopState {};

struct RequestBattle {
  int attacker_id_;
  int defender_id_;
  CoordPair at_;
  Terrain terrain_;
};

struct FinishBattle {
  BattleCharacterProxy attacker_;
  BattleCharacterProxy defender_;
};

struct StateTransition {
  using V = std::variant<NoTransition, PopState, RequestBattle, FinishBattle>;
  V transition_;

  template <typename T>
  requires( IS_VARIANT_MEMBER_V<T, V> )
  StateTransition( T opt ) : transition_( opt ) {
  }
};

}  // namespace game::state::transition
