#pragma once

#include <chrono>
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
 * Depth is counted atomically so MOVE and ATTACK make depth = 2
 */
class MinimaxAI : public IAlgorithm {
 public:
  struct SearchStats {
    unsigned long nodes_visited_ = 0;
    unsigned long leaf_evaluations_ = 0;
    unsigned long cutoffs_ = 0;
  };

 private:
  uint16_t depth_;

  [[nodiscard]] static double alphaBeta( game::StateBattle& state, unsigned int depth, double alpha, double beta,
                                         double init_att_strength, double init_def_strength, SearchStats& stats );
  void printSearchStats( std::chrono::steady_clock::duration elapsed, const SearchStats& stats, bool attacker_turn,
                         const game::state::transition::UserCommand& best_move, double best_score,
                         const game::state::transition::UserCommand* second_best_move, double second_best_score ) const;

 public:
  // MinimaxAI() = default;
  MinimaxAI( uint16_t depth );
  [[nodiscard]] game::state::transition::UserCommand getBestMove( game::StateBattle& state_battle ) override;
  [[nodiscard]] static std::shared_ptr<Move> getBestMove( std::reference_wrapper<Battle> battle, uint32_t depth );
  [[nodiscard]] static std::shared_ptr<Move> getBestMove( std::reference_wrapper<Battle> battle, uint32_t depth,
                                                          bool maximizing_player );
  [[nodiscard]] static double evaluate( std::reference_wrapper<Battle> battle_state );
};