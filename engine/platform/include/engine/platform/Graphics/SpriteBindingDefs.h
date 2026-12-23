#pragma once

#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

#include <engine/model/IGraphics/ISpriteFactory.h>
#include <engine/model/IGraphics/SpriteBinding.h>

#include <core/Artifact/Artifact.h>
#include <core/Character/Character.h>
#include <core/Game/StateBattle.h>
#include <core/Game/StateOverworld.h>
#include <core/Misc/ProjectLib.h>
#include <core/Unit/UnitStack.h>
#include <core/Unit/UnitsLib.h>
#include <core/WorldMap/OverworldObstacle.h>

template <>
struct SpriteBinding<HexagonType, game::StateBattle> {
  [[nodiscard]] static TextureSource source( HexagonType hexagon_type ) noexcept;
};

template <>
struct SpriteBinding<Artifact> {
  [[nodiscard]] static TextureSource source( const Artifact& artifact ) noexcept;
};

template <>
struct SpriteBinding<Terrain, game::StateOverworld> {
  [[nodiscard]] static TextureSource source( Terrain terrain ) noexcept;
};

template <>
struct SpriteBinding<Terrain, game::StateBattle> {
  [[nodiscard]] static TextureSource source( Terrain terrain ) noexcept;
};

template <>
struct SpriteBinding<OverworldObstacle, game::StateOverworld> {
  [[nodiscard]] static TextureSource source( const OverworldObstacle& overworld_obstacle_type ) noexcept;
};

template <>
struct SpriteBinding<Character, game::StateOverworld> {
  [[nodiscard]] static TextureSource source( const Character& character ) noexcept;
};

template <>
struct SpriteBinding<Character, game::StateBattle> {
  [[nodiscard]] static TextureSource source( const Character& character ) noexcept;
};

template <>
struct SpriteBinding<UnitStack, game::StateBattle> {
  [[nodiscard]] static TextureSource source( CastleUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( ConfluxUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( WarMachineType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( RampartUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( TowerUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( InfernoUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( NecropolisUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( DungeonUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( StrongholdUnitType unit_type ) noexcept;
  [[nodiscard]] static TextureSource source( FortressUnitType unit_type ) noexcept;

  [[nodiscard]] static TextureSource source( const UnitStack& unit_stack ) noexcept;
};