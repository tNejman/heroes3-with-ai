#pragma once

#include <chrono>
#include <cstddef>

#include "core/Algorithms/HeavyMCTSAlgorithm.h"
#include "core/Algorithms/ParallelRootMCTSAlgorithm.h"
#include "core/Algorithms/ParallelTreeMCTSAlgorithm.h"

class HeavyParallelTreeMCTSAlgorithm : public HeavyMCTSAlgorithm, public ParallelTreeMCTSAlgorithm {
 public:
  HeavyParallelTreeMCTSAlgorithm() = delete;
  HeavyParallelTreeMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                                  double const_attack_priority,
                                  std::size_t max_rollout_size = MCTSAlgorithm::DEFAULT_MAX_ROLLOUT_SIZE,
                                  std::size_t thread_count = std::thread::hardware_concurrency(),
                                  double cp_constant = std::numbers::sqrt2 ) noexcept
      : MCTSAlgorithm( time_limit, moved_by_attacker, max_rollout_size ),
        HeavyMCTSAlgorithm( time_limit, moved_by_attacker, max_rollout_size, const_attack_priority ),
        ParallelTreeMCTSAlgorithm( time_limit, moved_by_attacker, max_rollout_size, thread_count, cp_constant ) {
  }
};