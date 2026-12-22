#pragma once

#include <concepts>
#include <functional>
#include <optional>
#include <string>
#include <type_traits>

#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <aux/Enum.hpp>

const inline std::string DEFAULT_TEX_FILE_FORMAT = ".png";

struct TextureSource {
  std::string path_prefix_;
  std::string path_;
  std::string path_suffix_ = DEFAULT_TEX_FILE_FORMAT;
  std::optional<sf::IntRect> crop_ = std::nullopt;
  std::function<void( sf::Texture& )> tex_cleanup_fun_ = nullptr;
  std::function<void( sf::Sprite& )> sprite_cleanup_fun_ = nullptr;

  [[nodiscard]] std::string getFullPath() const noexcept {
    return path_prefix_ + path_ + path_suffix_;
  }
};

namespace game::state {

class IState;

}  // namespace game::state

template <typename Object, std::derived_from<game::state::IState> GlobalState = game::state::IState>
struct SpriteBinding {
  static constexpr bool IS_UNBOUND = true;
};

namespace sprite_binding_detail {

template <typename Object, typename GlobalState>
concept Specialized = !requires { SpriteBinding<Object, GlobalState>::IS_UNBOUND; };

}  // namespace sprite_binding_detail

template <typename Object, std::derived_from<game::state::IState> GlobalState = game::state::IState>
using ResolvedSpriteBinding =
    std::conditional_t<sprite_binding_detail::Specialized<Object, GlobalState>, SpriteBinding<Object, GlobalState>,
                       SpriteBinding<Object, game::state::IState>>;

template <typename Object, typename GlobalState, typename... Params>
concept SpriteBound = std::derived_from<GlobalState, game::state::IState> && ( Enum<Params> && ... )
                      && requires( const Object& object, Params... params ) {
                           {
                             ResolvedSpriteBinding<Object, GlobalState>::source( object, params... )
                           } -> std::same_as<TextureSource>;
                         };