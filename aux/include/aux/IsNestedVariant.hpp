#pragma once

#include <variant>

template <class T, class V>
constexpr bool IS_VARIANT_MEMBER = false;
template <class T, class... Members>
constexpr bool IS_VARIANT_MEMBER<T, std::variant<Members...>> = ( std::is_same_v<T, Members> || ... );

template <class T, class V>
constexpr bool IS_NESTED_VARIANT_MEMBER = false;
template <class T, class... Members>
constexpr bool IS_NESTED_VARIANT_MEMBER<T, std::variant<Members...>> = ( IS_VARIANT_MEMBER<T, Members> || ... );

template <class T, class V>
concept member_of_variant = IS_VARIANT_MEMBER<T, V>;
template <class T, class V>
concept member_of_nested_variant = IS_NESTED_VARIANT_MEMBER<T, V>;