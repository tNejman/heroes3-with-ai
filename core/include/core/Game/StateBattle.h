#pragma once

#include <memory>
#include <vector>

#include <engine/model/IGame/IState.h>
#include <engine/model/IGraphics/IRVisitor.h>

#include "core/Battle/Battle.h"
#include "core/Game/Context.h"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"

namespace game {

// class StateBattle : public game::StateOf<BattleCommand, BattleSystemCommand> {
class StateBattle : public state::IState {
 private:
  Battle battle_;

  [[nodiscard]] static std::vector<state::transition::BattleCommand> createMoveCommands( const Battle& ) noexcept;
  [[nodiscard]] static std::vector<state::transition::BattleCommand> createAttackCommands( const Battle& ) noexcept;
  [[nodiscard]] static std::vector<state::transition::BattleCommand> createWaitCommands( const Battle& ) noexcept;

  [[nodiscard]] state::transition::StateTransition handleMoveStack( const state::transition::BattleCommand& ) noexcept;
  [[nodiscard]] state::transition::StateTransition handleAttackStack( const state::transition::BattleCommand&,
                                                                      bool deterministic ) noexcept;
  [[nodiscard]] state::transition::StateTransition handleWait() noexcept;
  // StateTransition handleDefend( const Defend & ) noexcept;

 public:
  StateBattle() = delete;
  [[nodiscard]] StateBattle( const StateBattle& ) noexcept = default;
  [[nodiscard]] StateBattle( StateBattle&& ) noexcept = default;
  [[nodiscard]] StateBattle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender,
                             Terrain background ) noexcept;
  [[nodiscard]] StateBattle( Battle& battle ) noexcept;
  ~StateBattle() noexcept override = default;
  StateBattle& operator=( const StateBattle& ) = delete;
  StateBattle& operator=( StateBattle&& ) = delete;

  [[nodiscard]] bool isCommandForThisState( const state::transition::UserCommand& command ) const noexcept override;
  [[nodiscard]] bool isCommandForThisState( const state::transition::SystemCommand& command ) const noexcept override;

  [[nodiscard]] std::vector<state::transition::UserCommand> legalCommands() const noexcept override;
  [[nodiscard]] bool isLegalCommand( const state::transition::UserCommand& command ) const noexcept override;
  [[nodiscard]] state::transition::StateTransition applyCommand(
      const state::transition::UserCommand& command ) noexcept override;
  [[nodiscard]] state::transition::StateTransition applyCommand( const state::transition::UserCommand& command,
                                                                 bool deterministic ) noexcept override;
  [[nodiscard]] state::transition::StateTransition applyCommand( const state::transition::UserCommand& command,
                                                                 Context& context ) noexcept override;

  void applySystemCommand( const state::transition::SystemCommand& command, Context& context ) noexcept override;

  [[gnu::returns_nonnull]] Battle* getBattle() noexcept override;

  void accept( IRVisitor& visitor ) const noexcept override;

  [[nodiscard]] const Battle& viewBattle() const noexcept;
  void setBattle( Battle& battle ) noexcept;
  StateBattle copy();
};

}  // namespace game
