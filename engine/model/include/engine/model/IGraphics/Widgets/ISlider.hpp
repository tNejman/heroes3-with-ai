#pragma once

#include <algorithm>
#include <aux/Range.hpp>
#include <cmath>
#include <meta>
#include <optional>
#include <string>
#include <string_view>

#include "SFML/Graphics/Rect.hpp"
#include "aux/AlmostEqualDF.hpp"
#include "aux/Err.hpp"

class Slider {  // NOLINT(cppcoreguidelines-special-member-functions)
 private:
  sf::IntRect location_and_size_;
  std::string_view label_;
  int decimal_precision_in_printing_;
  double min_val_;
  double max_val_;
  std::optional<double> step_;
  double current_value_;

 public:
  virtual ~Slider() = default;
  [[nodiscard]] consteval Slider( const std::string& label, sf::IntRect location_and_size,
                                  int decimal_precision_in_printing, double min_val, double max_val,
                                  std::optional<double> step, double default_value ) noexcept;
  [[nodiscard]] constexpr sf::IntRect getLocationAndSizeRect() const noexcept;
  [[nodiscard]] constexpr std::string_view getLabel() const noexcept;
  [[nodiscard]] constexpr int getDecimalPrecisionInPrinting() const noexcept;
  [[nodiscard]] constexpr double getNormalized() const noexcept;
  constexpr void setNormalized( double normalized_new_val ) noexcept;
  constexpr void setValue( double new_value ) noexcept;
  [[nodiscard]] constexpr double getMin() const noexcept;
  [[nodiscard]] constexpr double getMax() const noexcept;
  [[nodiscard]] constexpr double getCurrentVal() const noexcept;
  [[nodiscard]] constexpr std::optional<double> getStep() const noexcept;
};

/* ==== @CONSTEXPR IMPL ==== */

[[nodiscard]] consteval Slider::Slider( const std::string& label, sf::IntRect location_and_size,
                                        int decimal_precision_in_printing, double min_val, double max_val,
                                        std::optional<double> step, double default_value ) noexcept
    : location_and_size_( location_and_size ),
      label_( std::define_static_string( label ) ),
      decimal_precision_in_printing_( decimal_precision_in_printing ),
      min_val_( min_val ),
      max_val_( max_val ),
      step_( step ),
      current_value_( default_value ) {
  err::passCondOrAbort( location_and_size.position.x >= 0 && location_and_size.position.y >= 0 );
  err::passCondOrAbort( location_and_size.size.x > 0 && location_and_size.size.y > 0 );
  err::passCondOrAbort( min_val_ < max_val_ );
  err::passCondOrAbort( step_ <= ( max_val_ - min_val_ ) );
  err::passCondOrAbort( current_value_ >= min_val_ && current_value_ <= max_val_ );
}

[[nodiscard]] constexpr sf::IntRect Slider::getLocationAndSizeRect() const noexcept {
  return location_and_size_;
}

[[nodiscard]] constexpr std::string_view Slider::getLabel() const noexcept {
  return label_;
}

[[nodiscard]] constexpr int Slider::getDecimalPrecisionInPrinting() const noexcept {
  return decimal_precision_in_printing_;
}

[[nodiscard]] constexpr double Slider::getNormalized() const noexcept {
  return ( current_value_ - min_val_ ) / ( max_val_ - min_val_ );
}

constexpr void Slider::setNormalized( double normalized_new_val ) noexcept {
  err::passCondOrAbort( normalized_new_val >= 0.0 && normalized_new_val <= 1.0 );
  double denormalized = min_val_ + ( normalized_new_val * ( max_val_ - min_val_ ) );
  setValue( denormalized );
}

constexpr void Slider::setValue( double new_value ) noexcept {
  double clamped = std::clamp( min_val_, new_value, max_val_ );

  if ( !step_.has_value() ) {
    current_value_ = clamped;
  } else if ( almostEqual( clamped, min_val_ ) ) {
    current_value_ = min_val_;
  } else if ( almostEqual( clamped, max_val_ ) ) {
    current_value_ = max_val_;
  } else {
    current_value_ = std::round( clamped / ( *step_ ) ) * ( *step_ );
  }
}

[[nodiscard]] constexpr double Slider::getMin() const noexcept {
  return min_val_;
}

[[nodiscard]] constexpr double Slider::getMax() const noexcept {
  return max_val_;
}

[[nodiscard]] constexpr double Slider::getCurrentVal() const noexcept {
  return current_value_;
}

[[nodiscard]] constexpr std::optional<double> Slider::getStep() const noexcept {
  return step_;
}