#pragma once

#include <optional>

#include <engine/model/IGame/Coords.h>
#include <engine/model/IGraphics/IRVisitor.h>

#include <core/Game/UserCommand.hpp>

struct MouseCoords {
  int x_;
  int y_;
};

class MouseHandler : public IRVisitor {
 private:
  MouseCoords mouse_coords_;
  game::state::transition::UserCommand command_ = game::state::transition::None{};

  [[nodiscard]] std::optional<CoordPair> getHexagonCoordsFromClick( int mx, int my ) const noexcept;
  [[nodiscard]] bool pointInHexagon( int px, int py, double hex_x, double hex_y ) const noexcept;

 public:
  void updateMouseCoords( MouseCoords ) noexcept;
  [[nodiscard]] game::state::transition::UserCommand getCommand() noexcept;

  void visit( const game::StateOverworld& state ) noexcept override;
  void visit( const game::StateBattle& state ) noexcept override;
};