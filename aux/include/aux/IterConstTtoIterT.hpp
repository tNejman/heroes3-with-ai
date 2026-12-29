#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <vector>

template <typename T, size_t N>
[[nodiscard]] std::array<T*, N> arrayConstTptrToArrayTptr( const std::array<const T*, N>& const_t_ptr_array ) noexcept {
  std::array<T*, N> t_ptr_array;

  for ( size_t i = 0; i < const_t_ptr_array.size(); ++i ) {
    t_ptr_array[i] = const_cast<T*>( const_t_ptr_array[i] );
  }

  return t_ptr_array;
}

template <typename T>
[[nodiscard]] std::vector<T*> vectorConstTptrToVectorTptr( const std::vector<const T*>& const_t_ptr_vector ) noexcept {
  std::vector<T*> t_ptr_vector;
  t_ptr_vector.reserve( const_t_ptr_vector.size() );

  for ( const T* const_t_ptr : const_t_ptr_vector ) {
    t_ptr_vector.push_back( const_cast<T*>( const_t_ptr ) );
  }

  return t_ptr_vector;
}

template <typename T>
[[nodiscard]] std::vector<std::reference_wrapper<T>> vectorConstTrefToVectorTref(
    const std::vector<std::reference_wrapper<const T>> const_t_ref_vector ) noexcept {
  std::vector<std::reference_wrapper<T>> t_ref_vector;
  t_ref_vector.reserve( const_t_ref_vector.size() );

  for ( const T& const_t_ref : const_t_ref_vector ) {
    t_ref_vector.emplace_back( const_cast<T&>( const_t_ref ) );
  }

  return t_ref_vector;
}