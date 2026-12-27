#pragma once

#include <vector>

template <typename T>
[[nodiscard]] std::vector<T*> vectorConstTptrToVectorTptr( std::vector<const T*> const_t_ptr_vector ) noexcept {
  std::vector<T*> t_ptr_vector;
  t_ptr_vector.reserve( const_t_ptr_vector.size() );

  for ( const T* const_t_ptr : const_t_ptr_vector ) {
    t_ptr_vector.push_back( const_cast<T*>( const_t_ptr ) );
  }

  return t_ptr_vector;
}