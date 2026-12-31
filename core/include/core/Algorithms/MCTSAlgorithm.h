#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "core/Algorithms/IAlgorithm.hpp"
#include "core/Battle/Battle.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.hpp"

class Move;
struct CoordPair;
class Battle;
class UnitStack;

class MCTSAlgorithm : public IAlgorithm {
 public:
  class MCTSNode {
   private:
    MCTSNode* parent_ = nullptr;
    int visits_ = 0;
    double score_ = 0.0;
    bool moved_by_attacker_ = true;
    game::state::transition::UserCommand move_;
    std::vector<MCTSNode> children_;
    void populateNodeWithMoves( Battle& battle );

   public:
    MCTSNode( MCTSNode& parent, const game::state::transition::UserCommand& move ) noexcept;
    MCTSNode( MCTSNode* parent, const game::state::transition::UserCommand& move, bool moved_by_attacker ) noexcept;
    MCTSNode( const MCTSNode& ) = delete;
    MCTSNode& operator=( const MCTSNode& ) = delete;
    MCTSNode( MCTSNode&& other ) noexcept;
    MCTSNode& operator=( MCTSNode&& other ) noexcept;
    ~MCTSNode() = default;
    [[nodiscard]] const std::vector<MCTSAlgorithm::MCTSNode>& getChildren() const noexcept;
    [[nodiscard]] game::state::transition::UserCommand getMove() const noexcept;
    [[nodiscard]] MCTSAlgorithm::MCTSNode& getBestChild() noexcept;
    [[nodiscard]] MCTSAlgorithm::MCTSNode& getBestChildWithUCT() noexcept;
    [[nodiscard]] MCTSAlgorithm::MCTSNode& getMostVisitedChild() noexcept;
    [[nodiscard]] int getVisits() const noexcept;
    [[nodiscard]] double getScore() const noexcept;
    // for multithread
    void mergeStats( int visits, double score ) noexcept;
    void mergeChildStats( std::size_t index, int visits, double score ) noexcept;
    void printSearchStats( std::chrono::steady_clock::duration elapsed, const MCTSNode& best_child,
                           std::size_t max_rollout_size ) const;
    void setMoves( const std::vector<game::state::transition::UserCommand>& moves, bool moved_by_attacker );
    void setMoves( std::vector<game::state::transition::UserCommand>&& moves, bool moved_by_attacker );
    [[nodiscard]] std::pair<MCTSAlgorithm::MCTSNode*, bool> selection( game::StateBattle& state_battle ) noexcept;
    void backPropagate( double value ) noexcept;
    [[nodiscard]] std::pair<MCTSAlgorithm::MCTSNode*, bool> nodeExpansion( game::StateBattle& state_battle );
    friend class MCTS;
    [[nodiscard]] double uctValue() const noexcept;
  };

 private:
  std::chrono::milliseconds time_limit_{};
  std::size_t max_rollout_size_{ DEFAULT_MAX_ROLLOUT_SIZE };
  MCTSNode base_node_;

 public:
  static constexpr std::size_t DEFAULT_MAX_ROLLOUT_SIZE = 20;
  MCTSAlgorithm() = delete;
  MCTSAlgorithm( std::chrono::milliseconds time_limit, bool moved_by_attacker,
                 std::size_t max_rollout_size = DEFAULT_MAX_ROLLOUT_SIZE ) noexcept;
  [[nodiscard]] game::state::transition::UserCommand getBestMove( game::StateBattle& state_battle ) override;

 protected:
  [[nodiscard]] virtual double rollout( game::StateBattle& state_battle, double initial_attack_army,
                                        double initial_defender_army ) noexcept;
  [[nodiscard]] static double evaluateBattleState( const Battle& final_battle, double init_att_strength,
                                                   double init_def_strength ) noexcept;
  [[nodiscard]] std::chrono::milliseconds getTimeLimit() const noexcept;
  [[nodiscard]] std::size_t getMaxRolloutSize() const noexcept;
  [[nodiscard]] static bool isAttackerTurnState( const Battle& battle ) noexcept;
  [[nodiscard]] static double calculateArmyStrength( const Character& ch ) noexcept;
};