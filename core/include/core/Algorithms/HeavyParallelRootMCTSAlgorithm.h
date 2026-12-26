#pragma once

#include <chrono>
#include <cstddef>

#include "core/Algorithms/HeavyMCTSAlgorithm.h"
#include "core/Algorithms/ParallelRootMCTSAlgorithm.h"

class HeavyParallelRootMCTSAlgorithm : public HeavyMCTSAlgorithm, public ParallelRootMCTSAlgorithm {
 public:
  HeavyParallelRootMCTSAlgorithm() = delete;
  HeavyParallelRootMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                                  double const_attack_priority, std::size_t thread_count = 0  ) noexcept
      : MCTSAlgorithm( time_limit, moved_by_attacker ),
        HeavyMCTSAlgorithm( time_limit, moved_by_attacker,
                       const_attack_priority ),
        ParallelRootMCTSAlgorithm( time_limit, moved_by_attacker, thread_count ) {
  }
};