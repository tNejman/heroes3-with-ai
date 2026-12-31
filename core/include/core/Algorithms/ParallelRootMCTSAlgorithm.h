#pragma once

#include <chrono>
#include <cstddef>

#include "core/Algorithms/MCTSAlgorithm.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.hpp"

class ParallelRootMCTSAlgorithm : public virtual MCTSAlgorithm {
 private:
  std::size_t thread_count_{};

  [[nodiscard]] static std::size_t resolveThreadCount( std::size_t requested ) noexcept;

 public:
  ParallelRootMCTSAlgorithm() = delete;
  ParallelRootMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                             std::size_t max_rollout_size = MCTSAlgorithm::DEFAULT_MAX_ROLLOUT_SIZE,
                             std::size_t thread_count = 0 ) noexcept;
  ParallelRootMCTSAlgorithm& operator=( const ParallelRootMCTSAlgorithm& ) = delete;
  ParallelRootMCTSAlgorithm& operator=( ParallelRootMCTSAlgorithm&& ) = delete;
  [[nodiscard]] game::state::transition::UserCommand getBestMove( game::StateBattle& state_battle ) override;
  [[nodiscard]] std::size_t getThreadCount() const noexcept;
};