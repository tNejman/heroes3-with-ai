#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "core/Algorithms/IAlgorithm.hpp"
#include "core/Battle/Battle.h"
#include "core/Game/StateBattle.h"
#include "core/Game/UserCommand.h"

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
    UserCommand move_;
    std::vector<MCTSNode> children_;
    void populateNodeWithMoves( Battle& battle );

   public:
    MCTSNode( MCTSNode& parent, const UserCommand& move ) noexcept;
    MCTSNode( MCTSNode* parent, const UserCommand& move ) noexcept;
    [[nodiscard]] std::vector<MCTSAlgorithm::MCTSNode> getChildren() const noexcept;
    [[nodiscard]] UserCommand getMove() const noexcept;
    [[nodiscard]] MCTSAlgorithm::MCTSNode& getBestChild() noexcept;
    [[nodiscard]] MCTSAlgorithm::MCTSNode& getMostVisitedChild() noexcept;

    void setMoves( const std::vector<UserCommand>& moves );
    void setMoves( std::vector<UserCommand>&& moves );
    [[nodiscard]] std::pair<MCTSAlgorithm::MCTSNode*, bool> selection(game::StateBattle& state_battle) noexcept;
    void backPropagate( double value ) noexcept;
    [[nodiscard]] double rollout( game::StateBattle& state_battle ) const noexcept;
    [[nodiscard]] MCTSNode* nodeExpansion( game::StateBattle& state_battle );
    friend class MCTS;
    [[nodiscard]] double uctValue() const noexcept;
  };

 private:
  std::chrono::milliseconds time_limit_{};
  MCTSNode base_node_;

  // static double evaluator(std::shared_ptr<Battle> battle, std::shared_ptr<Move> move);
 public:
  MCTSAlgorithm() = delete;
  // MCTSAlgorithm( std::chrono::milliseconds time_limit, MCTSNode base_node ) noexcept;
  MCTSAlgorithm( std::chrono::milliseconds time_limit) noexcept;
  [[nodiscard]] UserCommand getBestMove( game::StateBattle& state_battle ) override;
};