#pragma once

#include <cassert>
#include <cstddef>
#include <iostream>
#include <type_traits>
#include <utility>

/**
 * @brief
 * ShiftPair represents a shift whether positive or negative
 * in cartesian coordinate system
 *
 * @param dx_
 * Shift either left or right
 * @param dy_
 * Shift either up or down
 */
struct ShiftPair {
 public:
  int dx_;  // NOLINT(misc-non-private-member-variables-in-classes)
  int dy_;  // NOLINT(misc-non-private-member-variables-in-classes)

  ShiftPair() = delete;
  [[nodiscard]] constexpr ShiftPair( int dx, int dy ) : dx_( dx ), dy_( dy ) {
  }

  [[nodiscard]] ShiftPair operator+( const ShiftPair& other ) const noexcept;
  [[nodiscard]] ShiftPair operator-( const ShiftPair& other ) const noexcept;
  [[nodiscard]] auto operator<=>( const ShiftPair& other ) const noexcept = default;
};

/**
 * @brief
 * CoordPair represents a pair of strictly positive
 * coordinates in cartesian coordinate system
 *
 * @param x_
 * x coordinate
 * @param y_
 * y coordinate
 */
struct CoordPair {
  int x_;  // NOLINT(misc-non-private-member-variables-in-classes)
  int y_;  // NOLINT(misc-non-private-member-variables-in-classes)

  CoordPair() = delete;

  template <typename T>
  requires( std::is_integral_v<T> )
  [[nodiscard]] constexpr CoordPair( T x, T y ) noexcept  // NOLINT(bugprone-easily-swappable-parameters)
      : x_( static_cast<int>( x ) ), y_( static_cast<int>( y ) ) {
  }

  [[nodiscard]] CoordPair operator+( const CoordPair& other ) const noexcept;
  [[nodiscard]] CoordPair operator+( const ShiftPair& shift ) const noexcept;
  [[nodiscard]] CoordPair operator-( const CoordPair& other ) const noexcept;
  CoordPair& operator+=( const CoordPair& other ) noexcept;
  CoordPair& operator+=( const ShiftPair& shift ) noexcept;
  friend std::ostream& operator<<( std::ostream& os, const CoordPair& coord ) noexcept;  // TODO make run only in debug
  [[nodiscard]] auto operator<=>( const CoordPair& other ) const noexcept = default;

  [[nodiscard]] double distanceFrom( const CoordPair& other ) const noexcept;
  [[nodiscard]] size_t xAsId() const noexcept;
  [[nodiscard]] size_t yAsId() const noexcept;
  [[nodiscard]] std::pair<size_t, size_t> asIds() const noexcept;
};