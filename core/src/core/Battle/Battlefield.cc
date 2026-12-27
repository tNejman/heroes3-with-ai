#include "core/Battle/BattleField.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include <stdlib.h>

#include <engine/model/IGame/Coords.h>

#include <aux/Err.hpp>
#include <aux/VectorConstTptrToVectorTptr.hpp>

#include "core/Battle/TileObject.hpp"
#include "core/Misc/ProjectLib.h"

BattleField::BattleField( Terrain background ) : background_( background ) {};

[[nodiscard]] bool BattleField::areCoordsInBounds( CoordPair coords ) noexcept {
  return coords.x_ >= 0 && coords.x_ < MAP_WIDTH_BF && coords.y_ >= 0 && coords.y_ < MAP_HEIGHT_BF;
}

[[nodiscard]] const BattleGrid& BattleField::getGrid() const noexcept {
  return battle_grid_;
}

[[nodiscard]] std::optional<CoordPair> BattleField::getCoordsOfaTileObject(
    const TileObject& tile_object ) const noexcept {
  for ( size_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( size_t y = 0; y < MAP_HEIGHT_BF; ++y ) {
      if ( battle_grid_[x, y] == &tile_object ) {
        return CoordPair{ x, y };
      }
    }
  }

  return std::nullopt;
}

[[nodiscard]] const TileObject* BattleField::getTileObjectFromCoords( CoordPair coords ) const noexcept {
  if ( !areCoordsInBounds( coords ) ) {
    return nullptr;
  }

  return battle_grid_[coords];
}

[[nodiscard]] TileObject* BattleField::getTileObjectFromCoords( CoordPair coords ) noexcept {
  return const_cast<TileObject*>( std::as_const( *this ).getTileObjectFromCoords( coords ) );
}

[[nodiscard]] std::vector<const TileObject*> BattleField::getNeighboursOf( CoordPair coords ) const noexcept {
  const auto& directions = ( coords.y_ % 2 == 0 ) ? EVEN_DIRECTIONS_BATTLE : ODD_DIRECTIONS_BATTLE;
  std::vector<const TileObject*> neighbours;
  neighbours.reserve( directions.size() );

  std::ranges::transform( directions, neighbours.begin(), [&]( const auto& dir ) -> TileObject* {
    const CoordPair new_coords = coords + dir;
    return ( areCoordsInBounds( new_coords ) ) ? battle_grid_[new_coords.xAsId()][new_coords.yAsId()] : nullptr;
  } );

  return neighbours;
}

[[nodiscard]] std::vector<TileObject*> BattleField::getNeighboursOf( CoordPair coords ) noexcept {
  const auto const_neighbours = std::as_const( *this ).getNeighboursOf( coords );
  return vectorConstTptrToVectorTptr( const_neighbours );
};

[[nodiscard]] std::vector<const TileObject*> BattleField::getNeighboursOf(
    const TileObject& tile_object ) const noexcept {
  const auto maybe_coords = getCoordsOfaTileObject( tile_object );

  if ( !maybe_coords.has_value() ) {
    err::abort( "No neighbour found" );
  }

  return getNeighboursOf( *maybe_coords );
}

[[nodiscard]] std::vector<TileObject*> BattleField::getNeighboursOf( const TileObject& tile_object ) noexcept {
  const auto const_neighbours = std::as_const( *this ).getNeighboursOf( tile_object );
  return vectorConstTptrToVectorTptr( const_neighbours );
}

std::vector<CoordPair> BattleField::getCoordPairs( CoordPair coords ) {
  const auto [x, y] = coords.asIds();

  std::vector<CoordPair> tmp;
  if ( y % 2 == 0U ) {
    if ( y < MAP_HEIGHT_BF - 1 && x < MAP_WIDTH_BF - 1 ) {
      tmp.emplace_back( x + 1, y + 1 );
    }
    if ( x < MAP_WIDTH_BF - 1 ) {
      tmp.emplace_back( x + 1, y );
    }
    if ( y > 0 && x < MAP_WIDTH_BF - 1 ) {
      tmp.emplace_back( x + 1, y - 1 );
    }
    if ( y > 0 ) {
      tmp.emplace_back( x, y - 1 );
    }
    if ( x > 0 ) {
      tmp.emplace_back( x - 1, y );
    }
    if ( y < MAP_HEIGHT_BF - 1 ) {
      tmp.emplace_back( x, y + 1 );
    }
  } else {
    if ( y < MAP_HEIGHT_BF - 1 ) {
      tmp.emplace_back( x, y + 1 );
    }
    if ( x < MAP_WIDTH_BF - 1 ) {
      tmp.emplace_back( x + 1, y );
    }
    if ( y > 0 ) {
      tmp.emplace_back( x, y - 1 );
    }
    if ( x > 0 && y > 0 ) {
      tmp.emplace_back( x - 1, y - 1 );
    }
    if ( x > 0 ) {
      tmp.emplace_back( x - 1, y );
    }
    if ( x > 0 && y < MAP_HEIGHT_BF - 1 ) {
      tmp.emplace_back( x - 1, y + 1 );
    }
  }
  return tmp;
}

[[nodiscard]] Terrain BattleField::getBackground() const noexcept {
  return background_;
}

[[nodiscard]] const TileObject* BattleField::getObjectOnGrid( CoordPair location ) const noexcept {
  err::passCondOrAbort( areCoordsInBounds( location ) );
  return battle_grid_[location];
}

[[nodiscard]] TileObject* BattleField::getObjectOnGrid( CoordPair location ) noexcept {
  err::passCondOrAbort( areCoordsInBounds( location ) );
  return battle_grid_[location];
}

void BattleField::setObjectOnGrid( CoordPair location, TileObject* object ) noexcept {
  err::passCondOrAbort( areCoordsInBounds( location ), "tried setting an object outside grid: x=", location.x_,
                        ", y=", location.y_ );

  battle_grid_[location] = object;
}

void BattleField::resetObjectOnGrid( CoordPair location ) noexcept {
  battle_grid_[location] = nullptr;
}