#pragma once

#include <array>
#include <optional>
#include <vector>

#include <engine/model/IGame/Coords.h>
#include <engine/model/IGame/Matrix.hpp>

#include "core/Battle/TileObject.hpp"
#include "core/Misc/ProjectLib.h"

class GridTile;

using BattleGrid = Matrix<TileObject*, MAP_WIDTH_BF, MAP_HEIGHT_BF>;

class BattleField {
 private:
  BattleGrid battle_grid_;
  Terrain background_;

 public:
  using NeighboursConst = std::array<const TileObject*, DIRECTION_COUNT_BATTLE>;
  using Neighbours = std::array<TileObject*, DIRECTION_COUNT_BATTLE>;

  [[nodiscard]] BattleField( Terrain background );

  [[nodiscard]] static bool areCoordsInBounds( CoordPair coords ) noexcept;

  [[nodiscard]] const BattleGrid& getGrid() const noexcept;
  [[nodiscard]] std::optional<CoordPair> getCoordsOfaTileObject( const TileObject& ) const noexcept;
  [[nodiscard]] const TileObject* getTileObjectFromCoords( CoordPair ) const noexcept;
  [[nodiscard]] TileObject* getTileObjectFromCoords( CoordPair ) noexcept;
  [[nodiscard]] NeighboursConst getNeighboursOf( CoordPair ) const noexcept;
  [[nodiscard]] Neighbours getNeighboursOf( CoordPair ) noexcept;
  [[nodiscard]] NeighboursConst getNeighboursOf( const TileObject& ) const noexcept;
  [[nodiscard]] Neighbours getNeighboursOf( const TileObject& ) noexcept;
  [[nodiscard]] static std::vector<CoordPair> getCoordPairs(
      CoordPair ) noexcept;  // @TODO update name and cleanup function
  [[nodiscard]] Terrain getBackground() const noexcept;
  [[nodiscard]] const TileObject* getObjectOnGrid( CoordPair location ) const noexcept;
  [[nodiscard]] TileObject* getObjectOnGrid( CoordPair location ) noexcept;
  void setObjectOnGrid( CoordPair location, TileObject* object ) noexcept;
  void resetObjectOnGrid( CoordPair location ) noexcept;
};