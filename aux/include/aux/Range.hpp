#pragma once

#include <type_traits>
template <typename RangeT, typename StepT>
requires( std::is_arithmetic_v<RangeT> && std::is_arithmetic_v<StepT>
          && ( std::is_same_v<RangeT, StepT> || (std::is_integral_v<RangeT> && std::is_floating_point_v<StepT>)) )
struct Range {
  RangeT min_val_;
  RangeT max_val_;
  StepT step_;
};