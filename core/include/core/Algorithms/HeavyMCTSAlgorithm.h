#pragma once

#include "core/Algorithms/MCTSAlgorithm.h"

class HeavyMCTSAlgorithm : public MCTSAlgorithm {
 private:
  double const_attack_priority_ = 0.6;
  [[nodiscard]] const UserCommand& pickHeavyCommand( const Battle& battle,
                                                     const std::vector<UserCommand>& legal_moves ) const noexcept;

 public:
  HeavyMCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                      double const_attack_priority ) noexcept;

  using MCTSAlgorithm::MCTSAlgorithm;

 protected:
  [[nodiscard]] double rollout( game::StateBattle& state_battle, double initial_attack_army,
                                double initial_defender_army ) noexcept override;
};