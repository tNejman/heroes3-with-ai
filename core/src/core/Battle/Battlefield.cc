#include "core/Battle/BattleField.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <engine/model/IGame/Coords.h>

#include "aux/VectorConstTptrToVectorTptr.hpp"
#include <aux/Err.hpp>

#include "core/Battle/TileObject.hpp"
#include "core/Exceptions/CoordinateOutOfBoundsException.hpp"
#include "core/Misc/ProjectLib.h"

BattleField::BattleField( Terrain background ) : battle_grid_(), background_( background ) {};

[[nodiscard]] bool BattleField::areCoordsInBounds( CoordPair coords ) noexcept {
  return coords >= CoordPair{ 0, 0 } && coords < CoordPair{ MAP_WIDTH_BF, MAP_HEIGHT_BF };
}

[[nodiscard]] const BattleGrid<TileObject*>& BattleField::getGrid() const noexcept {
  return battle_grid_;
}

[[nodiscard]] std::optional<CoordPair> BattleField::getCoordsOfaTileObject(
    const TileObject& tile_object ) const noexcept {
  for ( size_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( size_t y = 0; y < MAP_HEIGHT_BF; ++y ) {
      if ( battle_grid_[x][y] == &tile_object ) {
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

  return battle_grid_[coords.xAsId()][coords.yAsId()];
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
