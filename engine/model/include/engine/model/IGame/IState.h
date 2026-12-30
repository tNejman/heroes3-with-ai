#pragma once

#include <vector>

#include "engine/model/IGraphics/IRVisitor.h"

class Battle;

namespace game {

class Context;  // user must implement

namespace state {

namespace transition {

struct StateTransition;  // user must implement
struct UserCommand;      // user must implement
struct SystemCommand;    // user must implement

}  // namespace transition

class IState {  // NOLINT(cppcoreguidelines-special-member-functions)
 public:
  virtual ~IState() = default;

  [[nodiscard]] virtual bool isCommandForThisState( const transition::UserCommand& command ) const noexcept = 0;
  [[nodiscard]] virtual bool isCommandForThisState( const transition::SystemCommand& command ) const noexcept = 0;

  [[nodiscard]] virtual std::vector<transition::UserCommand> legalCommands() const noexcept = 0;
  [[nodiscard]] virtual bool isLegalCommand( const transition::UserCommand& command ) const noexcept = 0;
  [[nodiscard]] virtual transition::StateTransition applyCommand( const transition::UserCommand& command ) noexcept = 0;
  [[nodiscard]] virtual transition::StateTransition applyCommand( const transition::UserCommand& command,
                                                                  Context& context ) noexcept = 0;
  [[nodiscard]] virtual transition::StateTransition applyCommand( const transition::UserCommand& command,
                                                                  bool deterministic ) noexcept = 0;

  virtual void applySystemCommand( const transition::SystemCommand& command, Context& context ) noexcept = 0;

  virtual Battle* getBattle() noexcept = 0;

  virtual void accept( IRVisitor& visitor ) const noexcept = 0;
};

}  // namespace state

}  // namespace game
