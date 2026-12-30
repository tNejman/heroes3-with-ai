#pragma once

#include <variant>

template <class T>
concept is_variant = requires( T& t ) { []<class... Ts>( const std::variant<Ts...>& ) {}( t ); };