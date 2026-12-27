#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "engine/model/IGame/Coords.h"

#include "core/Battle/BattleField.h"
#include "core/Misc/ProjectLib.h"

TEST( LayoutTest, check_up_right_neighbour_even ) {
  BattleField battlefield{ Terrain::GRASS };
  for ( uint32_t x = 0; x < MAP_WIDTH_BF - 1; ++x ) {
    for ( uint32_t y = 0; y < MAP_HEIGHT_BF - 1; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[UR],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + EVEN_DIRECTIONS_BATTLE[UR] ) );
    };
  }
  // top row
  const uint32_t max_y = MAP_HEIGHT_BF - 1;
  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, max_y ) )[UR], nullptr );
  }
  // right column
  const uint32_t max_x = MAP_WIDTH_BF - 1;
  for ( uint32_t y = 0; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( max_x, y ) )[UR], nullptr );
  }
}

TEST( LayoutTest, check_right_neighbour_even ) {
  BattleField battlefield{ Terrain::GRASS };
  for ( uint32_t x = 0; x < MAP_WIDTH_BF - 1; ++x ) {
    for ( uint32_t y = 0; y < MAP_HEIGHT_BF; ++y ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[R],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + EVEN_DIRECTIONS_BATTLE[R] ) );
    }
  }
  // right column
  const uint32_t max_x = MAP_WIDTH_BF - 1;
  for ( uint32_t y = 0; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( max_x, y ) )[R], nullptr );
  }
}

TEST( LayoutTest, check_down_right_neighbour_even ) {
  BattleField battlefield{ Terrain::GRASS };
  for ( uint32_t x = 0; x < MAP_WIDTH_BF - 1; ++x ) {
    for ( uint32_t y = 2; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[DR],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + EVEN_DIRECTIONS_BATTLE[DR] ) );
    }
  }
  // max right col
  const uint32_t max_x = MAP_WIDTH_BF - 1;
  for ( uint32_t y = 2; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( max_x, y ) )[DR], nullptr );
  }
  // max bottom row
  const uint32_t min_y = 0U;
  for ( uint32_t x = 0; x < MAP_WIDTH_BF - 1; ++x ) {
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, min_y ) )[DR], nullptr );
  }
}

TEST( LayoutTest, check_down_left_neighbour_even ) {
  BattleField battlefield{ Terrain::GRASS };
  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 2; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[DL],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + EVEN_DIRECTIONS_BATTLE[DL] ) );
    }
  }
  // max bottom row
  const uint32_t min_y = 0U;
  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, min_y ) )[DL], nullptr );
  }
}

TEST( LayoutTest, check_left_neighbour_even ) {
  BattleField battlefield{ Terrain::GRASS };
  for ( uint32_t x = 1; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 0; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[L],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + EVEN_DIRECTIONS_BATTLE[L] ) );
    }
  }
  const uint32_t min_x = 0U;
  for ( uint32_t y = 0; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( min_x, y ) )[L], nullptr );
  }
}

TEST( LayoutTest, check_up_left_neighbour_even ) {
  BattleField battlefield{ Terrain::GRASS };
  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 0; y < MAP_HEIGHT_BF - 1; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[UL],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + EVEN_DIRECTIONS_BATTLE[UL] ) );
    }
  }
  const uint32_t max_y = MAP_HEIGHT_BF - 1;
  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, max_y ) )[UL], nullptr );
  }
}

TEST( LayoutTest, check_up_right_neighbour_odd ) {
  BattleField battlefield{ Terrain::GRASS };

  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[UR],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + ODD_DIRECTIONS_BATTLE[UR] ) );
    }
  }
}

TEST( LayoutTest, check_right_neighbour_odd ) {
  BattleField battlefield{ Terrain::GRASS };

  for ( uint32_t x = 0; x < MAP_WIDTH_BF - 1; ++x ) {
    for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[R],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + ODD_DIRECTIONS_BATTLE[R] ) );
    }
  }
  const uint32_t max_x = MAP_WIDTH_BF - 1;
  for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( max_x, y ) )[R], nullptr );
  }
}

TEST( LayoutTest, check_down_right_neighbour_odd ) {
  BattleField battlefield{ Terrain::GRASS };

  for ( uint32_t x = 0; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[DR],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + ODD_DIRECTIONS_BATTLE[DR] ) );
    }
  }
}

TEST( LayoutTest, check_down_left_neighbour_odd ) {
  BattleField battlefield{ Terrain::GRASS };

  for ( uint32_t x = 1; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[DL],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + ODD_DIRECTIONS_BATTLE[DL] ) );
    }
  }
  const uint32_t min_x = 0U;
  for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( min_x, y ) )[DL], nullptr );
  }
}

TEST( LayoutTest, check_left_neighbour_odd ) {
  BattleField battlefield{ Terrain::GRASS };

  for ( uint32_t x = 1; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[L],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + ODD_DIRECTIONS_BATTLE[L] ) );
    }
  }
  const uint32_t min_x = 0U;
  for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( min_x, y ) )[L], nullptr );
  }
}

TEST( LayoutTest, check_up_left_neighbour_odd ) {
  BattleField battlefield{ Terrain::GRASS };

  for ( uint32_t x = 1; x < MAP_WIDTH_BF; ++x ) {
    for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
      ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( x, y ) )[UL],
                 battlefield.getTileObjectFromCoords( CoordPair( x, y ) + ODD_DIRECTIONS_BATTLE[UL] ) );
    }
  }
  const uint32_t min_x = 0U;
  for ( uint32_t y = 1; y < MAP_HEIGHT_BF; y += 2 ) {
    if ( y >= MAP_HEIGHT_BF ) {
      continue;
    }
    ASSERT_EQ( battlefield.getNeighboursOf( CoordPair( min_x, y ) )[UL], nullptr );
  }
}

// WIP
// TEST( LayoutConnection, checkingIfConnected ) {
//   std::unique_ptr<BattleField> battlefield = std::make_unique<BattleField>();
//   ASSERT_EQ(2,battlefield.ifConnected(0,0,2,1));
// }

// TEST( LayoutConnection, checkingIfConnectedfar ) {
//   std::unique_ptr<BattleField> battlefield = std::make_unique<BattleField>();
//   ASSERT_EQ(19,battlefield.ifConnected(0,0,14,10));
// }