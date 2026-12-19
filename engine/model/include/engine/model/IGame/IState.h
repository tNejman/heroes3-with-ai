#pragma once

#include <vector>

#include "engine/model/IGraphics/IRVisitor.h"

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
  [[nodiscard]] virtual bool isCommandForThisState(
      const game::state::transition::UserCommand& command ) const noexcept = 0;
  [[nodiscard]] virtual bool isCommandForThisState( const transition::SystemCommand& command ) const noexcept = 0;

  [[nodiscard]] virtual std::vector<transition::UserCommand> legalCommands() const noexcept = 0;
  [[nodiscard]] virtual transition::StateTransition applyCommand( const game::state::transition::UserCommand&,
                                                                  Context& ) noexcept = 0;
  [[nodiscard]] virtual bool isLegalCommand( const game::state::transition::UserCommand& ) const noexcept = 0;

  virtual void applySystemCommand( const transition::SystemCommand&, Context& ) noexcept = 0;

  virtual void accept( IRVisitor& v ) const noexcept = 0;
};

/* ==== ==== */

// template <typename RequiredUserCommandType, typename RequiredSystemCommandType>
// // requires( IS_VARIANT_MEMBER_V<RequiredUserCommandType, UserCommand> )
// //         && (IS_VARIANT_MEMBER_V<RequiredSystemCommandType, SystemCommand>)
// class StateOf : public IState {
//  public:
//   [[nodiscard]] bool isCommandForThisState( const game::state::transition::UserCommand& command ) const noexcept
//   final {
//     return std::holds_alternative<RequiredUserCommandType>( command );
//   }

//   [[nodiscard]] bool isCommandForThisState( const SystemCommand& command ) const noexcept final {
//     return std::holds_alternative<RequiredSystemCommandType>( command );
//   }
// };

}  // namespace state

}  // namespace game
