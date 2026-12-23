#pragma once

#include <cassert>
#include <cstddef>
#include <random>
#include <vector>
namespace {
static inline std::mt19937& getRng() {
  thread_local std::mt19937 gen{ std::random_device{}() };
  return gen;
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
}  // namespace