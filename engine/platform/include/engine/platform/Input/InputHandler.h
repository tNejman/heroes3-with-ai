#pragma once

#include <SFML/Window/Event.hpp>

#include <engine/model/IGame/Coords.h>

#include <core/Game/Game.h>
#include <core/Game/UserCommand.hpp>
#include <core/Misc/ProjectLib.h>

class InputHandler {
 private:
  static inline bool was_input_just_processed_ = false;

  [[nodiscard]] static CoordPair calculateNewCharacterPosition( CoordPair old_coords,
                                                                CharacterMoveDirection direction ) noexcept;

  [[nodiscard]] static game::state::transition::UserCommand processMouseInput( const sf::Event&, const Game&,
                                                                               int window_scale ) noexcept;
  [[nodiscard]] static game::state::transition::UserCommand processKeyboardInput( const sf::Event&,
                                                                                  const Game& ) noexcept;

 public:
  [[nodiscard]] static game::state::transition::UserCommand processInput( const sf::Event&, const Game&,
                                                                          int window_scale ) noexcept;
};