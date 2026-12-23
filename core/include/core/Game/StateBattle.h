#pragma once

#include <memory>
#include <vector>

#include "core/Battle/Battle.h"
#include "core/Game/Context.h"
#include "core/Game/IState.h"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.h"
#include "core/Misc/ProjectLib.h"
#include "engine/model/IGraphics/IRVisitor.h"

namespace game {
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class StateBattle : public game::StateOf<BattleCommand, BattleSystemCommand> {
 private:
  Battle battle_;

  [[nodiscard]] static std::vector<BattleCommand> createMoveCommands( const Battle &battle ) noexcept;
  [[nodiscard]] static std::vector<BattleCommand> createAttackCommands( const Battle &battle ) noexcept;
  [[nodiscard]] static std::vector<BattleCommand> createWaitCommands( const Battle &battle ) noexcept;

  [[nodiscard]] game::StateTransition handleMoveStack( const BattleCommand & ) noexcept;
  [[nodiscard]] game::StateTransition handleAttackStack( const BattleCommand &, bool deterministic ) noexcept;
  [[nodiscard]] game::StateTransition handleWait() noexcept;
  // StateTransition handleDefend( const Defend & ) noexcept;

 public:
  StateBattle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background );
  StateBattle( const StateBattle & ) = default;
  StateBattle( StateBattle && ) = default;
  ~StateBattle() override = default;
  StateBattle( Battle &battle );

  [[nodiscard]] std::vector<UserCommand> legalCommands() const noexcept override;
  [[nodiscard]] std::vector<UserCommand> legalCommands( const Battle &battle ) const noexcept;
  [[nodiscard]] game::StateTransition applyCommand( const UserCommand &, game::Context & ) noexcept override;
  [[nodiscard]] game::StateTransition applyCommand( const UserCommand & ) noexcept override;
  [[nodiscard]] game::StateTransition applyCommand( const UserCommand &command, bool deterministic ) noexcept override;
  [[nodiscard]] bool isLegalCommand( const UserCommand & ) const noexcept override;

  void applySystemCommand( const SystemCommand &, game::Context & ) noexcept override;

  void accept( IRVisitor &v ) const noexcept override;
  [[gnu::returns_nonnull]] Battle *getBattle() noexcept override;
  const Battle &viewBattle() const noexcept;
  void setBattle( Battle &battle ) noexcept;
  game::StateBattle copy();
};

}  // namespace game