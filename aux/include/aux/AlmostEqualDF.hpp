#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>

[[nodiscard]] constexpr bool almostEqual(
    double a, double b,
    double relative_epsilon = 1e-9,    // NOLINT(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers)
    double absolute_epislon = 1e-12 )  // NOLINT(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers)
    noexcept {
  return std::abs( a - b ) <= std::max( relative_epsilon, absolute_epislon * std::max( std::abs( a ), std::abs( b ) ) );
}