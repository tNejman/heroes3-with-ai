#pragma once

#include <memory>

#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.hpp"

struct CoordPair;
class Battle;
class UnitStack;

class IAlgorithm {
 private:
 public:
  IAlgorithm() noexcept = default;
  IAlgorithm( const IAlgorithm& ) noexcept = default;
  IAlgorithm& operator=( const IAlgorithm& ) noexcept = default;
  IAlgorithm( IAlgorithm&& ) noexcept = default;
  IAlgorithm& operator=( IAlgorithm&& ) noexcept = default;
  virtual ~IAlgorithm() noexcept = default;
  [[nodiscard]] virtual game::state::transition::UserCommand getBestMove( game::StateBattle& state_battle ) = 0;
};