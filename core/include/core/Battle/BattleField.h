#pragma once

#include <array>
#include <optional>
#include <vector>

#include <engine/model/IGame/Coords.h>

#include "core/Battle/TileObject.hpp"
#include "core/Misc/ProjectLib.h"

class GridTile;

template <typename TileInGrid>
using BattleGrid = std::array<std::array<TileInGrid, MAP_HEIGHT_BF>, MAP_WIDTH_BF>;

class BattleField {
 private:
  BattleGrid<TileObject*> battle_grid_;
  Terrain background_;

 public:
  BattleField( Terrain background );

  [[nodiscard]] static bool areCoordsInBounds( CoordPair coords ) noexcept;

  [[nodiscard]] const BattleGrid<TileObject*>& getGrid() const noexcept;
  [[nodiscard]] std::optional<CoordPair> getCoordsOfaTileObject( const TileObject& ) const noexcept;
  [[nodiscard]] const TileObject* getTileObjectFromCoords( CoordPair ) const noexcept;
  [[nodiscard]] TileObject* getTileObjectFromCoords( CoordPair ) noexcept;
  [[nodiscard]] std::vector<const TileObject*> getNeighboursOf( CoordPair ) const noexcept;
  [[nodiscard]] std::vector<TileObject*> getNeighboursOf( CoordPair ) noexcept;
  [[nodiscard]] std::vector<const TileObject*> getNeighboursOf( const TileObject& ) const noexcept;
  [[nodiscard]] std::vector<TileObject*> getNeighboursOf( const TileObject& ) noexcept;
  // int createRandomObstacles( int amount );         // TODO
  static std::vector<CoordPair> getCoordPairs( CoordPair );  // @TODO update name and cleanup function
  [[nodiscard]] Terrain getBackground() const noexcept;
};