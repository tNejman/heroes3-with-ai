#include <memory>
#include <optional>

#include <gtest/gtest.h>

#include "engine/model/IGame/Coords.h"
#include "engine/model/IGraphics/Visitor.h"

#include "aux/Builder.hpp"

#include "core/Battle/Battle.h"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"
#include "core/Misc/BuilderDefaults.hpp"  // IWYU pragma: keep
#include "core/Misc/ProjectLib.h"
#include "core/Unit/Faction.hpp"
#include "core/Unit/UnitStack.h"
#include "core/Unit/UnitsLib.h"

// NOLINTBEGIN(cppcoreguidelines-avoid-magic-numbers, readability-magic-numbers)

TEST( BattleTest, checkattacking ) {
  UnitStack pikeman_army{ CastleUnitType::PIKEMAN, 30 };
  UnitStack angel_army{ CastleUnitType::ANGEL, 1 };

  Character character1 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character2 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();

  auto& pikeman_ref = character1.army().recruitUnitStack( pikeman_army );
  auto& angel_ref = character2.army().recruitUnitStack( angel_army );
  std::unique_ptr<Battle> battle = std::make_unique<Battle>( character1, character2, Terrain::GRASS );
  battle->attack( pikeman_ref, angel_ref );
  ASSERT_EQ( angel_ref.getSize(), 1 );
  battle->attack( angel_ref, pikeman_ref );
  ASSERT_TRUE( pikeman_ref.getSize() < 30 );
}

TEST( BattleTest, checkingattacking ) {
  Character character1 =
      Builder<Character>{}
          .setName( "John" )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 10, .defense_ = 10, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .build();
  Character character2 =
      Builder<Character>{}
          .setName( "Silverhand" )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .build();
  Character character3 =
      Builder<Character>{}
          .setName( "V" )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 100, .defense_ = 100, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .build();
  Character character4 =
      Builder<Character>{}
          .setName( "Panam" )
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 },
              character::Stats::Misc{ .morale_ = 2, .luck_ = -3 } } )
          .build();

  auto& pikeman_john_ref = character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  auto& angel_silverhand_ref = character2.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  auto& angel_v_ref = character3.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  auto& pikeman_panam_ref = character4.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );

  std::unique_ptr<Battle> battle = std::make_unique<Battle>( character1, character2, Terrain::GRASS );
  std::unique_ptr<Battle> battle_v_panam = std::make_unique<Battle>( character3, character4, Terrain::GRASS );

  battle->attack( pikeman_john_ref, angel_silverhand_ref );
  ASSERT_EQ( angel_silverhand_ref.getSize(), 1 );
  battle->attack( angel_silverhand_ref, pikeman_john_ref );
  ASSERT_TRUE( pikeman_john_ref.getSize() < 30 );
  battle_v_panam->attack( angel_v_ref, pikeman_panam_ref );
  ASSERT_TRUE( pikeman_john_ref.getHealthPool() > pikeman_panam_ref.getHealthPool() );
}

TEST( BattleTest, checkingMaxattackBonus ) {
  Character character1 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 4000, .defense_ = 4000, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character2 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character3 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 100, .defense_ = 100, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character4 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();

  auto& pikeman_john_ref = character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  auto& angel_silverhand_ref = character2.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  auto& angel_v_ref = character3.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  auto& pikeman_panam_ref = character4.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );

  std::unique_ptr<Battle> battle = std::make_unique<Battle>( character1, character2, Terrain::GRASS );
  std::unique_ptr<Battle> battle_v_panam = std::make_unique<Battle>( character3, character4, Terrain::GRASS );

  battle->attack( angel_silverhand_ref, pikeman_john_ref );
  ASSERT_TRUE( pikeman_john_ref.getSize() < 30 );
  battle_v_panam->attack( angel_v_ref, pikeman_panam_ref );
  ASSERT_TRUE( pikeman_panam_ref.getSize() < 30 );
  ASSERT_EQ( pikeman_john_ref.getHealthPool(), pikeman_panam_ref.getHealthPool() );
}

TEST( BattleTest, checkingMaxdefenseBonus ) {
  Character character1 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 200, .defense_ = 200, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character2 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character3 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 100, .defense_ = 100, .power_ = 100, .knowledge_ = 10 } } )
                             .build();
  Character character4 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 5 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 5 } );
  character3.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 5 } );
  character4.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 5 } );

  std::shared_ptr<Battle> battle = std::make_shared<Battle>( character1, character2, Terrain::GRASS );
  std::shared_ptr<Battle> battle_v_panam = std::make_shared<Battle>( character3, character4, Terrain::GRASS );

  ASSERT_NE( character1.army().getParty()[0], std::nullopt );
  ASSERT_NE( character3.army().getParty()[0], std::nullopt );

  UnitStack& angel_john_ref = battle->getArmy( Battle::Side::ATTACKER )[0];
  UnitStack& angel_silverhand_ref = battle->getArmy( Battle::Side::DEFENDER )[0];
  UnitStack& angel_v_ref = battle_v_panam->getArmy( Battle::Side::ATTACKER )[0];
  UnitStack& angel_panam_ref = battle_v_panam->getArmy( Battle::Side::DEFENDER )[0];

  battle->attack( angel_silverhand_ref, angel_john_ref );
  battle_v_panam->attack( angel_panam_ref, angel_v_ref );

  // when UnitStack is destroyed, its shared_ptr turned into nullptr everywhere globally
  ASSERT_EQ( battle->getCharacterProxy( Battle::Side::ATTACKER ).army().getParty()[0], std::nullopt );
  ASSERT_EQ( battle_v_panam->getCharacterProxy( Battle::Side::ATTACKER ).army().getParty()[0], std::nullopt );
}

TEST( BattleTestMoving, checksettingarmies ) {
  Character character1 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character2 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();

  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );

  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 2 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 3 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 4 } );
  std::unique_ptr<Battle> battle = std::make_unique<Battle>( character1, character2, Terrain::GRASS );

  auto& pikeman_army = battle->getArmy( Battle::Side::ATTACKER )[0].get();
  auto& pikeman_2_army = battle->getArmy( Battle::Side::ATTACKER )[1].get();
  auto& pikeman_3_army = battle->getArmy( Battle::Side::ATTACKER )[2].get();

  auto& angel_army = battle->getArmy( Battle::Side::DEFENDER )[0].get();
  auto& swordsman_army = battle->getArmy( Battle::Side::DEFENDER )[1].get();
  auto& swordsman_2_army = battle->getArmy( Battle::Side::DEFENDER )[2].get();
  auto& swordsman_3_army = battle->getArmy( Battle::Side::DEFENDER )[3].get();

  ASSERT_EQ( &pikeman_army, battle->getBattlefield().getTileObjectFromCoords( { 0, 0 } ) );
  ASSERT_EQ( &pikeman_2_army, battle->getBattlefield().getTileObjectFromCoords( { 0, 2 } ) );
  ASSERT_EQ( &pikeman_3_army, battle->getBattlefield().getTileObjectFromCoords( { 0, 4 } ) );

  ASSERT_EQ( &angel_army, battle->getBattlefield().getTileObjectFromCoords( { 14, 0 } ) );
  ASSERT_EQ( &swordsman_army, battle->getBattlefield().getTileObjectFromCoords( { 14, 2 } ) );
  ASSERT_EQ( &swordsman_2_army, battle->getBattlefield().getTileObjectFromCoords( { 14, 4 } ) );
  ASSERT_EQ( &swordsman_3_army, battle->getBattlefield().getTileObjectFromCoords( { 14, 5 } ) );
}

TEST( BattleTestMoving, checkmovingarmies ) {
  Character character1 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character2 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();

  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );

  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 2 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 3 } );
  character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 4 } );

  std::unique_ptr<Battle> battle = std::make_unique<Battle>( character1, character2, Terrain::GRASS );

  UnitStack& pikeman_army = battle->getArmy( Battle::Side::ATTACKER )[0];
  UnitStack& pikeman_2_army = battle->getArmy( Battle::Side::ATTACKER )[1];
  UnitStack& pikeman_3_army = battle->getArmy( Battle::Side::ATTACKER )[2];

  UnitStack& angel_army = battle->getArmy( Battle::Side::DEFENDER )[0];
  UnitStack& swordsman_army = battle->getArmy( Battle::Side::DEFENDER )[1];
  UnitStack& swordsman_2_army = battle->getArmy( Battle::Side::DEFENDER )[2];
  UnitStack& swordsman_3_army = battle->getArmy( Battle::Side::DEFENDER )[3];

  ASSERT_EQ( &swordsman_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 14U, 2U ) ) );
  ASSERT_EQ( &swordsman_2_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 14U, 4U ) ) );
  ASSERT_EQ( &swordsman_3_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 14U, 5U ) ) );
  ASSERT_EQ( &pikeman_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 0U, 0U ) ) );
  ASSERT_EQ( &pikeman_2_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 0U, 2U ) ) );
  ASSERT_EQ( &pikeman_3_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 0U, 4U ) ) );
  ASSERT_EQ( &angel_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 14U, 0U ) ) );
  battle->move( angel_army, CoordPair( 0U, 9U ) );
  ASSERT_EQ( &angel_army, battle->getBattlefield().getTileObjectFromCoords( CoordPair( 0U, 9U ) ) );
}

TEST( BattleTestAttack, check_attacking_armies ) {
  Character character1 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();
  Character character2 = Builder<Character>{}
                             .setStats( character::Stats{ character::Stats::PrimarySkills{
                                 .attack_ = 0, .defense_ = 0, .power_ = 10, .knowledge_ = 10 } } )
                             .build();

  auto& pikeman_army = character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  auto& pikeman_2_army = character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  auto& pikeman_3_army = character1.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );

  auto& angel_army = character2.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 1 } );
  auto& swordsman_army = character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 2 } );
  auto& swordsman_2_army = character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 3 } );
  auto& swordsman_3_army = character2.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 4 } );

  std::unique_ptr<Battle> battle = std::make_unique<Battle>( character1, character2, Terrain::GRASS );

  battle->move( pikeman_army, CoordPair( 7U, 5U ) );
  battle->move( swordsman_army, CoordPair( 7U, 6U ) );
  battle->attack( pikeman_army, swordsman_army );
  ASSERT_TRUE( swordsman_army.getSize() < 2 );
  ASSERT_TRUE( pikeman_army.getSize() == 30 );
}

// NOLINTEND(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)