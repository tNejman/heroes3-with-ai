#pragma once

#include <chrono>
#include <cstdint>

#include "core/Algorithms/IAlgorithm.hpp"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"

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
                         const UserCommand& best_move, double best_score, const UserCommand* second_best_move,
                         double second_best_score ) const;

 public:
  explicit MinimaxAI( uint16_t depth ) noexcept;
  [[nodiscard]] UserCommand getBestMove( game::StateBattle& state_battle ) override;
};