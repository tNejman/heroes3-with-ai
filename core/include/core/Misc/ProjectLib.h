#pragma once
// Autor: Tomasz Nejman
// zawartość: zawiera stałe używane w grze

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>

#include <magic_enum/magic_enum.hpp>

#include <engine/model/IGame/Coords.h>

/*
====== WORLD MAP ======
*/

constexpr inline int WORLD_MAP_WIDTH = 100;   // 20
constexpr inline int WORLD_MAP_HEIGHT = 100;  // 20

enum class CharacterMoveDirection : uint8_t { UP_LEFT, UP, UP_RIGHT, RIGHT, DOWN_RIGHT, DOWN, DOWN_LEFT, LEFT };

constexpr std::array<ShiftPair, 8> WORLD_MAP_DIRECTIONS = { { ShiftPair{ -1, 1 },      // UL
                                                              ShiftPair{ 0, 1 },       // U
                                                              ShiftPair{ 1, 1 },       // UR
                                                              ShiftPair{ -1, 0 },      // R
                                                              ShiftPair{ 1, 0 },       // DR
                                                              ShiftPair{ -1, -1 },     // D
                                                              ShiftPair{ 0, -1 },      // DL
                                                              ShiftPair{ 1, -1 } } };  // L

static_assert( WORLD_MAP_DIRECTIONS.size() == static_cast<size_t>( magic_enum::enum_count<CharacterMoveDirection>() ) );

/*
====== BATTLE ======
*/

constexpr inline int MAP_WIDTH_BF = 15;
constexpr inline int MAP_HEIGHT_BF = 11;

enum BattleDirections : char { UR, R, DR, DL, L, UL };

// {0,0} in the middle, top and bottom rows are shifted right
constexpr std::array<ShiftPair, 6> EVEN_DIRECTIONS_BATTLE = { {
    { 1, 1 },   // UR
    { 1, 0 },   // R
    { 1, -1 },  // DR
    { 0, -1 },  // DL
    { -1, 0 },  // L
    { 0, 1 }    // UL
} };
/*
   EVEN_DIRECTIONS_BATTLE visual below
        {0, 1}, {1, 1},
   {-1,0},         {1, 0},
        {0,-1}, {1,-1}
*/

// {0,0} in the middle, top and bottom rows are shifted left
constexpr std::array<ShiftPair, 6> ODD_DIRECTIONS_BATTLE = { {
    { 0, 1 },    // UR
    { 1, 0 },    // R
    { 0, -1 },   // DR
    { -1, -1 },  // DL
    { -1, 0 },   // L
    { -1, 1 }    // UL
} };
/*
    ODD_DIRECTIONSS_BATTLE visual below
        {-1, 1}, { 0, 1},
    {-1, 0},        { 1, 0},
        {-1,-1}, {0, -1}
*/

constexpr inline int DIRECTION_COUNT_BATTLE = 6;

static_assert( EVEN_DIRECTIONS_BATTLE.size() == DIRECTION_COUNT_BATTLE );
static_assert( ODD_DIRECTIONS_BATTLE.size() == DIRECTION_COUNT_BATTLE );
static_assert( magic_enum::enum_count<BattleDirections>() == DIRECTION_COUNT_BATTLE );

constexpr inline int MELEE_UNIT_RANGE = 1;

constexpr CoordPair BATTLE_MAP_TOP_RIGHT_COORDS{ MAP_WIDTH_BF - 1, MAP_HEIGHT_BF - 1 };
constexpr CoordPair BATTLE_MAP_NOT_FOUND_COORDS{ 69'420, 69'420 };
// constexpr CoordPair BATTLE_MAP_PASS_COORDS = CoordPair( 100u, 100u );

/*
====== TERRAIN ======
*/

enum class Terrain : char { GRASS = 0, DIRT = 1, MOSTLY_GRASS = 2, ROCKS = 3, ROCKS_CRUSHED = 4, SAND = 5 };

const std::unordered_map<Terrain, double> TERRAIN_MOVEMENT_PENALTY = { { Terrain::GRASS, 1.0 },
                                                                       { Terrain::DIRT, 1.2 } };

/*
====== CHARACTER ======
*/

constexpr std::array<int, 11> EXPERIENCE_THRESHHOLDS = {
    0,      // 0
    0,      // 1
    1000,   // 2
    2000,   // 3
    3200,   // 4
    4600,   // 5
    6200,   // 6
    8000,   // 7
    10000,  // 8
    12200,  // 9
    14700   // 10 and above
};

const std::map<int, int> SPEED_TO_MOVEMENT = { {
    { 3, 1500 },
    { 4, 1560 },
    { 5, 1630 },
    { 6, 1700 },
    { 7, 1760 },
    { 8, 1830 },
    { 9, 1900 },
    { 10, 1960 },
    { 11, 2000 }  // accounts for 11 or more
} };

/*
====== MISC ======
*/

constexpr std::size_t AMOUNT_OF_RESOURCES = 7;

constexpr inline int FACTION_CONFLUX_ID_MARKER = 1;
constexpr inline int FACTION_CASTLE_ID_MARKER = 2;

/*
====== MINIMAX ======
*/

constexpr inline int MINIMAX_MAX_DEPTH = 5U;

/*
====== SAVING AND LOADING ======
*/

const std::string WORLD_MAP_INPUT_PATH = "in/world_map_in_2.txt";
const std::string CHARACTER_SAVE_START_MARKER = "CHARACTER";

/*
====== GAME ======
*/
