#pragma once

#include <chrono>
#include <string>

#include "aux/Builder.hpp"
#include "core/Algorithms/HeavyMCTSAlgorithm.h"
#include "core/Algorithms/HeavyParallelRootMCTSAlgorithm.h"
#include "core/Algorithms/MCTSAlgorithm.h"
#include "core/Algorithms/ParallelRootMCTSAlgorithm.h"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"
#include "engine/model/IGame/Coords.h"
// #include "core/Algorithms/MinimaxAI.h"

// NOLINTBEGIN(readability-identifier-naming)

template <>
struct BuilderDefaults<Character> {
  static constexpr CoordPair coords{ 0, 0 };
  static constexpr character::Type type = character::Type::FIRE_HERO;
  static inline const std::string name{ "John" };
  static constexpr bool is_user = false;
  static constexpr character::Stats stats{};
};

// template <>
// struct BuilderDefaults<MinimaxAI> {
//   static constexpr short unsigned int depth = 0;
// };

template <>
struct BuilderDefaults<MCTSAlgorithm> {
  static constexpr std::chrono::milliseconds time_limit{ std::chrono::milliseconds( 2000 ) };
  static constexpr bool moved_by_attacker{ false };
};
template <>
struct BuilderDefaults<HeavyMCTSAlgorithm> {
  static constexpr std::chrono::milliseconds time_limit{ std::chrono::milliseconds( 2000 ) };
  static constexpr bool moved_by_attacker{ false };
  static constexpr double const_attack_priority{ 0.7 };
};

template <>
struct BuilderDefaults<ParallelRootMCTSAlgorithm> {
  static constexpr std::chrono::milliseconds time_limit{ std::chrono::milliseconds( 2000 ) };
  static constexpr bool moved_by_attacker{ false };
  static constexpr std::size_t thread_count{ 4 };
};

template <>
struct BuilderDefaults<HeavyParallelRootMCTSAlgorithm> {
  static constexpr std::chrono::milliseconds time_limit{ std::chrono::milliseconds( 2000 ) };
  static constexpr bool moved_by_attacker{ false };
  static constexpr std::size_t thread_count{ 4 };
  static constexpr double const_attack_priority{ 0.7 };
};
template <>
struct BuilderIdGenerator<Character> {
  static inline auto generator = [next_id = 0]() mutable -> int { return next_id++; };
};

// NOLINTEND(readability-identifier-naming)