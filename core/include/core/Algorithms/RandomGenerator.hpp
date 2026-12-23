#pragma once

#include <cassert>
#include <cstddef>
#include <random>
#include <vector>

inline std::mt19937& getRng() {
  static thread_local std::mt19937 rng{ std::random_device{}() };
  return rng;
}

template <typename T>
[[nodiscard]] T& randomElement( std::vector<T>& v ) {
  assert( !v.empty() );
  std::uniform_int_distribution<std::size_t> dist( std::size_t{ 0 }, v.size() - 1 );
  return v[dist( getRng() )];
}

template <typename T>
[[nodiscard]] const T& randomElement( const std::vector<T>& v ) {
  assert( !v.empty() );
  std::uniform_int_distribution<std::size_t> dist( std::size_t{ 0 }, v.size() - 1 );
  return v[dist( getRng() )];
}