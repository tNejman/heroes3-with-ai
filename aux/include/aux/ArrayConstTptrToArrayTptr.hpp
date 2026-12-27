#pragma once

#include <array>
#include <cstddef>

template <typename T, size_t N>
[[nodiscard]] std::array<T*, N> arrayConstTptrToArrayTptr( std::array<const T*, N> const_t_ptr_array ) noexcept {
  std::array<T*, N> t_ptr_array;

  for ( size_t i = 0; i < const_t_ptr_array.size(); ++i ) {
    t_ptr_array[i] = const_cast<T*>( const_t_ptr_array[i] );
  }

  return t_ptr_array;
}