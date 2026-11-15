#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "core/Algorithms/IAlgorithm.hpp"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.hpp"

class Move;
struct CoordPair;
class Battle;
class UnitStack;

/**
 * @details
 * Attacker is the maximizing player, Defender is the minimizing player.
 */

class MinimaxAI : public IAlgorithm {
 private:
  uint16_t depth_;
  [[nodiscard]] static std::pair<std::shared_ptr<Move>, double> doMinimax( std::reference_wrapper<Battle> battle,
                                                                           uint32_t depth, double alpha, double beta,
                                                                           bool maximizing_player,
                                                                           std::shared_ptr<Move> move ) noexcept;
  [[nodiscard]] static std::pair<std::reference_wrapper<Move>, double> doMultiMinimax(
      std::reference_wrapper<Battle> battle, uint32_t depth, double alpha, double beta, bool maximizing_player,
      std::reference_wrapper<Move> move ) noexcept;
  [[nodiscard]] static CoordPair centerOfPowerOfArmy( std::vector<std::reference_wrapper<UnitStack>> army ) noexcept;
  [[nodiscard]] static double seekEnemy( std::reference_wrapper<Battle> battle, std::shared_ptr<Move> move ) noexcept;
  // static double evaluator(std::shared_ptr<Battle> battle, std::shared_ptr<Move> move);
 public:
  // MinimaxAI() = default;
  [[nodiscard]] MinimaxAI( uint16_t depth );
  [[nodiscard]] game::state::transition::UserCommand getBestMove( game::StateBattle& state_battle ) override;
  [[nodiscard]] static std::shared_ptr<Move> getBestMove( std::reference_wrapper<Battle> battle,
                                                          uint32_t depth ) noexcept;
  [[nodiscard]] static std::shared_ptr<Move> getBestMove( std::reference_wrapper<Battle> battle, uint32_t depth,
                                                          bool maximizing_player ) noexcept;
  [[nodiscard]] static double evaluate( std::reference_wrapper<Battle> battle_state ) noexcept;
};