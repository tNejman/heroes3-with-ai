#pragma once

#include <memory>
#include <vector>

#include <engine/model/IGame/IState.h>
#include <engine/model/IGraphics/IRVisitor.h>
#include <engine/model/IGraphics/Visitor.h>

#include "core/Game/Context.h"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/WorldMap/WorldMap.h"

namespace game {

// class StateOverworld : public game::StateOf<WorldMapCommand, WorldMapSystemCommand> {
class StateOverworld : public state::IState {
 private:
  WorldMap map_;

  struct CtorKey {
    explicit CtorKey() = default;
  };

 public:
  /**
   * @brief Construct a new State Overworld object
   * @note std::make_unique requires public ctor; key is to forbid creation other than through create methods
   */
  explicit StateOverworld( CtorKey, WorldMap&& world_map ) noexcept;

  [[nodiscard]] static std::unique_ptr<IState> createUniqueptr( WorldMap&& world_map ) noexcept;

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

  Battle* getBattle() noexcept override;

  void accept( IRVisitor& visitor ) const noexcept override;

  [[nodiscard]] const WorldMap& viewMap() const noexcept;

  void loadObstacles( std::vector<std::shared_ptr<OverworldObstacle>>& );  // TODO remove
};

}  // namespace game
