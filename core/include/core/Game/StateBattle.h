#pragma once

#include <memory>
#include <vector>

#include "core/Battle/Battle.h"
#include "core/Game/Context.h"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "engine/model/IGame/IState.h"
#include "engine/model/IGraphics/IRVisitor.h"

namespace game {

// class StateBattle : public game::StateOf<BattleCommand, BattleSystemCommand> {
class StateBattle : public state::IState {
 private:
  Battle battle_;

  [[nodiscard]] std::vector<state::transition::BattleCommand> createMoveCommands() const noexcept;
  [[nodiscard]] std::vector<state::transition::BattleCommand> createAttackCommands() const noexcept;
  [[nodiscard]] std::vector<state::transition::BattleCommand> createWaitCommands() const noexcept;

  [[nodiscard]] state::transition::StateTransition handleMoveStack(
      const game::state::transition::BattleCommand & ) noexcept;
  [[nodiscard]] state::transition::StateTransition handleAttackStack(
      const game::state::transition::BattleCommand & ) noexcept;
  [[nodiscard]] state::transition::StateTransition handleWait() noexcept;
  // StateTransition handleDefend( const Defend & ) noexcept;

 public:
  StateBattle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background );

  [[nodiscard]] bool isCommandForThisState( const state::transition::UserCommand &command ) const noexcept override;
  [[nodiscard]] bool isCommandForThisState( const state::transition::SystemCommand &command ) const noexcept override;

  [[nodiscard]] std::vector<state::transition::UserCommand> legalCommands() const noexcept override;
  [[nodiscard]] state::transition::StateTransition applyCommand( const state::transition::UserCommand &incoming_command,
                                                                 game::Context &game_context ) noexcept override;
  [[nodiscard]] bool isLegalCommand( const state::transition::UserCommand &incoming_command ) const noexcept override;

  void applySystemCommand( const state::transition::SystemCommand &incoming_command,
                           game::Context &gmae_context ) noexcept override;

  void accept( IRVisitor &v ) const noexcept override;

  const Battle &viewBattle() const noexcept;
};

}  // namespace game