#pragma once
// Autor: Tomasz Naszkowski
/* Zawartość klasy SpriteVisitor:
  - Klasa SpriteVisitor odpowiada za odwiedzanie różnych obiektów w grze i zwracanie odpowiednich tekstur.
  - Używa wzorca projektowego Visitor do oddzielenia logiki odwiedzania obiektów od ich implementacji.
  - Zawiera metody do odwiedzania różnych typów obiektów.
  - Każda metoda zwraca odpowiednią teksturę dla danego obiektu.
*/

#include <concepts>
#include <optional>
#include <string>
#include <utility>

#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

#include "engine/model/IGraphics/ISpriteFactory.h"
#include "engine/model/IGraphics/SpriteBinding.h"
#include "engine/model/IGraphics/Visitor.h"

#include "aux/Err.hpp"
#include "aux/HasMethod.hpp"
#include "aux/Visitor.hpp"

#include "core/Game/IState.h"

template <typename GameState>
requires( std::derived_from<GameState, game::IState> )
class SpriteVisitor : public GfxVisitor::Impl<SpriteVisitor<GameState>> {
 private:
  template <typename, typename, typename...>
  friend class visitor::VisitorImpl;

  std::optional<sf::Sprite> sprite_;

  template <typename T>
  void handleVisit( const T& t ) noexcept;

 public:
  [[nodiscard]] sf::Sprite extractSprite() noexcept;
};

template <typename GameState>
requires( std::derived_from<GameState, game::IState> )
template <typename T>
void SpriteVisitor<GameState>::handleVisit( const T& t ) noexcept {
  if constexpr ( SpriteBound<T, GameState> ) {
    sprite_ = SpriteFactory::make<T, GameState>( t );
  } else {
    static constexpr auto T_NAME = std::meta::display_string_of( ^^T );
    static constexpr auto GAME_STATE_NAME = std::meta::display_string_of( ^^GameState );

    err::abort( "no binding for " + std::string{ T_NAME } + " for state " + std::string{ GAME_STATE_NAME } +".\n"
      "[Note] Consider adding:'\n" 
      "template<>\n"
      "struct SpriteBinding<" + std::string{T_NAME} + ", " + std::string{GAME_STATE_NAME} + "> {\n"
      "[[nodiscard]] static TextureSource source( const " + std::string{T_NAME} + "& ) noexcept;\n"
      "};");
  }
}

template <typename GameState>
requires( std::derived_from<GameState, game::IState> )
sf::Sprite SpriteVisitor<GameState>::extractSprite() noexcept {
  sf::Sprite moved_sprite = std::move( *sprite_ );
  sprite_ = std::nullopt;
  return moved_sprite;
}