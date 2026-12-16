#include "engine/platform/Input/InputHandler.h"

#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <cstddef>
#include <optional>

#include "core/Game/Game.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "engine/model/IGame/Coords.h"
#include "engine/model/IGame/IState.h"
#include "engine/platform/Input/KeyboardHandler.h"
#include "engine/platform/Input/MouseHandler.h"

/* ===== @PRIVATE ===== */

CoordPair InputHandler::calculateNewCharacterPosition( CoordPair old_coords,
                                                       CharacterMoveDirection direction ) noexcept {
  return old_coords + WORLD_MAP_DIRECTIONS[static_cast<size_t>( direction )];
}

[[nodiscard]] game::state::transition::UserCommand InputHandler::processMouseInput( const sf::Event& event,
                                                                                    const Game& game,
                                                                                    int window_scale ) noexcept {
  const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>();
  if ( pressed->button != sf::Mouse::Button::Left ) {
    return game::state::transition::None{};
  }
  MouseHandler mouse_handler{};
  mouse_handler.updateMouseCoords(
      MouseCoords{ .x_ = pressed->position.x / window_scale, .y_ = pressed->position.y / window_scale } );
  game.getState().accept( mouse_handler );
  return mouse_handler.getCommand();
}

[[nodiscard]] game::state::transition::UserCommand InputHandler::processKeyboardInput( const sf::Event&,
                                                                                       const Game& game ) noexcept {
  KeyHandler key_handler{ false };
  key_handler.monitorKeyPresses();
  std::optional<CharacterMoveDirection> move_direction = key_handler.getMove();
  if ( !move_direction.has_value() ) {
    return game::state::transition::None{};
  }
  CoordPair source = game.getContext().getCurrentCharacter().getCoords();
  CoordPair destination = calculateNewCharacterPosition( source, *move_direction );
  return game::state::transition::MoveCharacter{ .source_ = source, .destination_ = destination };
}

game::state::transition::UserCommand InputHandler::processInput( const sf::Event& event, const Game& game,
                                                                 int window_scale ) noexcept {
  if ( event.is<sf::Event::MouseButtonPressed>() ) {
    return processMouseInput( event, game, window_scale );
  }
  return processKeyboardInput( event, game );
}