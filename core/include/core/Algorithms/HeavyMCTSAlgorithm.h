#pragma once

#include "core/Algorithms/MCTSAlgorithm.h"

class HeavyMCTSAlgorithm : public virtual MCTSAlgorithm {
 private:
  double const_attack_priority_ = 0.6;
  [[nodiscard]] const game::state::transition::UserCommand& pickHeavyCommand(
      const Battle& battle, const std::vector<game::state::transition::UserCommand>& legal_moves ) const noexcept;

 public:
  HeavyMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                      double const_attack_priority ) noexcept;

  HeavyMCTSAlgorithm& operator=( const HeavyMCTSAlgorithm& ) = delete;
  HeavyMCTSAlgorithm& operator=( HeavyMCTSAlgorithm&& ) = delete;
  using MCTSAlgorithm::MCTSAlgorithm;

 protected:
  [[nodiscard]] double rollout( game::StateBattle& state_battle, double initial_attack_army,
                                double initial_defender_army ) noexcept override;
};