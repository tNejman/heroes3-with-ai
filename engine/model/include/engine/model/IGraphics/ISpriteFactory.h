#pragma once

#include <SFML/Graphics/Sprite.hpp>

#include "engine/model/IGraphics/SpriteBinding.h"
#include "engine/model/IGraphics/TextureLoader.h"

enum class HexagonType : char { EMPTY, ATTACK, MOVE, IN_ACTION };

namespace sprite_factory_detail {

template <typename Object, typename GlobalState>
concept BindingVisible = sprite_binding_detail::Specialized<Object, GlobalState>
                         || sprite_binding_detail::Specialized<Object, game::state::IState>;

template <typename Object, typename GlobalState>
concept BindingMissing = !BindingVisible<Object, GlobalState>;

template <typename Object, typename GlobalState, typename... Params>
concept SourceMismatch = BindingVisible<Object, GlobalState> && !SpriteBound<Object, GlobalState, Params...>;

}  // namespace sprite_factory_detail

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
// these must be macros, not strings/char[] because 'delete' function accepts only string literal
#define SPRITE_FACTORY_MSG_MISSING                                                                              \
  "no SpriteBinding<Object, GlobalState> (nor <Object, IState>) specialization is visible in this translation " \
  "unit. '#include \"engine/platform/Graphics/SpriteBindingDefs.h\" // IWYU pragma: keep' in the calling file."
#define SPRITE_FACTORY_MSG_MISMATCH                                                                          \
  "SpriteBinding is specialized, but no source() overload accepts ( const Object&, Params... ) and returns " \
  "TextureSource. GlobalState must derive from game::IState and every Param must be an enum."
// NOLINTEND(cppcoreguidelines-macro-usage)

class SpriteFactory {
 private:
 public:
  SpriteFactory() = delete;
  ~SpriteFactory() = default;
  SpriteFactory( const SpriteFactory& ) = delete;
  SpriteFactory( SpriteFactory&& ) = delete;
  SpriteFactory& operator=( const SpriteFactory& ) = default;
  SpriteFactory& operator=( SpriteFactory&& ) = delete;

  template <typename Object, typename GlobalState = game::state::IState, typename... Params>
  requires SpriteBound<Object, GlobalState, Params...>
  [[nodiscard]] static constexpr TextureSource source( const Object& object, Params... params ) noexcept {
    return ResolvedSpriteBinding<Object, GlobalState>::source( object, params... );
  }

  template <typename Object, typename GlobalState = game::state::IState, typename... Params>
  requires sprite_factory_detail::BindingMissing<Object, GlobalState>
  static TextureSource source( const Object&, Params... ) = delete ( SPRITE_FACTORY_MSG_MISSING );

  template <typename Object, typename GlobalState = game::state::IState, typename... Params>
  requires sprite_factory_detail::SourceMismatch<Object, GlobalState, Params...>
  static TextureSource source( const Object&, Params... ) = delete ( SPRITE_FACTORY_MSG_MISMATCH );

  template <typename Object, typename GlobalState = game::state::IState, typename... Params>
  requires sprite_factory_detail::BindingMissing<Object, GlobalState>
  static sf::Sprite make( const Object&, Params... ) = delete ( SPRITE_FACTORY_MSG_MISSING );

  template <typename Object, typename GlobalState = game::state::IState, typename... Params>
  requires sprite_factory_detail::SourceMismatch<Object, GlobalState, Params...>
  static sf::Sprite make( const Object&, Params... ) = delete ( SPRITE_FACTORY_MSG_MISMATCH );

  template <typename Object, typename GlobalState = game::state::IState, typename... Params>
  requires SpriteBound<Object, GlobalState, Params...>
  [[nodiscard]] static sf::Sprite make( const Object& object, Params... params ) noexcept {
    const TextureSource texture_source{ source<Object, GlobalState>( object, params... ) };
    const sf::Texture& texture = TextureLoader::getTexture( texture_source );

    if ( texture_source.crop_.has_value() ) {
      return sf::Sprite{ texture, *texture_source.crop_ };
    }
    sf::Sprite sprite{ texture };
    if ( texture_source.sprite_cleanup_fun_ != nullptr ) {
      texture_source.sprite_cleanup_fun_( sprite );
    }
    return sprite;
  }

  static void flipSpriteHorizontally( sf::Sprite& ) noexcept;
};

#undef SPRITE_FACTORY_MSG_MISSING
#undef SPRITE_FACTORY_MSG_MISMATCH