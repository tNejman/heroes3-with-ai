#include <csignal>
#include <cstdlib>
#include <optional>
#include <type_traits>

#include <gtest/gtest.h>

#include "aux/Builder.hpp"

#include "core/Battle/Battle.h"
#include "core/Battle/BattleCharacterProxy.h"
#include "core/Character/Army.h"
#include "core/Character/Character.h"
#include "core/Character/Stats.h"
#include "core/Misc/BuilderDefaults.hpp"
#include "core/Misc/ProjectLib.h"
#include "core/Unit/Faction.hpp"
#include "core/Unit/UnitStack.h"
#include "core/Unit/UnitsLib.h"

namespace {

constexpr int MAX_MANA = 50;
constexpr int CURRENT_MANA = 30;

void setMana( Character& character, character::Stats::Mana mana ) {
  const_cast<character::Stats::Mana&>( character.stats().getMana() ) = mana;
}

const UnitStack& unitAt( const BattleCharacterProxy& proxy, character::PartySlot slot ) {
  return proxy.army().getPartyMember( slot ).value();
}

const UnitStack& unitAt( const Character& character, character::PartySlot slot ) {
  return character.army().getPartyMember( slot ).value();
}

}  // namespace

TEST( BattleCharacterProxyTest, cannotExistWithoutCharacter ) {
  EXPECT_FALSE( std::is_default_constructible_v<BattleCharacterProxy> );
}

TEST( BattleCharacterProxyTest, refersToOriginalCharacter ) {
  const Character character = Builder<Character>{}.setName( "Silverhand" ).build();
  const BattleCharacterProxy proxy{ character };

  EXPECT_EQ( &proxy.getCharacter(), &character );
  EXPECT_EQ( proxy.getCharacter().getId(), character.getId() );
  EXPECT_EQ( proxy.getCharacter().getName(), "Silverhand" );
}

TEST( BattleCharacterProxyTest, reportsWhetherCharacterIsUser ) {
  const Character user = Builder<Character>{}.setIsUser( true ).build();
  const Character ai = Builder<Character>{}.setIsUser( false ).build();

  EXPECT_TRUE( BattleCharacterProxy{ user }.isUser() );
  EXPECT_FALSE( BattleCharacterProxy{ ai }.isUser() );
}

TEST( BattleCharacterProxyTest, exposesCharacterStats ) {
  const Character character =
      Builder<Character>{}
          .setStats( character::Stats{
              character::Stats::PrimarySkills{ .attack_ = 1, .defense_ = 2, .power_ = 3, .knowledge_ = 4 },
              character::Stats::Misc{ .morale_ = 5, .luck_ = 6 } } )
          .build();
  const BattleCharacterProxy proxy{ character };

  EXPECT_EQ( proxy.stats().getPrimarySkills().attack_, 1 );
  EXPECT_EQ( proxy.stats().getPrimarySkills().defense_, 2 );
  EXPECT_EQ( proxy.stats().getPrimarySkills().power_, 3 );
  EXPECT_EQ( proxy.stats().getPrimarySkills().knowledge_, 4 );
  EXPECT_EQ( proxy.stats().getMisc().morale_, 5 );
  EXPECT_EQ( proxy.stats().getMisc().luck_, 6 );
}

TEST( BattleCharacterProxyTest, startsWithCurrentManaNotMaxMana ) {
  Character character = Builder<Character>{}.build();
  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = CURRENT_MANA } );
  const BattleCharacterProxy proxy{ character };

  EXPECT_EQ( proxy.getCurrentMana(), CURRENT_MANA );
}

TEST( BattleCharacterProxyTest, keepsItsManaWhenCharacterManaChanges ) {
  Character character = Builder<Character>{}.build();
  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = CURRENT_MANA } );
  const BattleCharacterProxy proxy{ character };

  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = 0 } );

  EXPECT_EQ( proxy.getCurrentMana(), CURRENT_MANA );
}

TEST( BattleCharacterProxyTest, handlesEmptyArmy ) {
  const Character character = Builder<Character>{}.build();
  const BattleCharacterProxy proxy{ character };

  EXPECT_EQ( proxy.army().getCurrentPartySize(), 0 );
  EXPECT_TRUE( proxy.army().getPartyNonNullOnly().empty() );
}

TEST( BattleCharacterProxyTest, copiesArmyKeepingSlots ) {
  Character character = Builder<Character>{}.build();
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 }, character::PartySlot::TWO );
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 2 }, character::PartySlot::SEVEN );
  const BattleCharacterProxy proxy{ character };

  ASSERT_EQ( proxy.army().getCurrentPartySize(), 2 );
  ASSERT_TRUE( proxy.army().getPartyMember( character::PartySlot::TWO ).has_value() );
  ASSERT_TRUE( proxy.army().getPartyMember( character::PartySlot::SEVEN ).has_value() );

  const UnitStack& pikemen = unitAt( proxy, character::PartySlot::TWO );
  const UnitStack& angels = unitAt( proxy, character::PartySlot::SEVEN );
  EXPECT_EQ( &pikemen.getData(), &unitAt( character, character::PartySlot::TWO ).getData() );
  EXPECT_EQ( pikemen.getSize(), 30 );
  EXPECT_EQ( &angels.getData(), &unitAt( character, character::PartySlot::SEVEN ).getData() );
  EXPECT_EQ( angels.getSize(), 2 );
}

TEST( BattleCharacterProxyTest, copiesUnitState ) {
  Character character = Builder<Character>{}.build();
  auto& original = character.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 3 } );
  original.setMorale( 2 );
  original.setLuck( -1 );
  original.modifyCurrentHealth( 1 );
  const BattleCharacterProxy proxy{ character };

  const UnitStack& copied = unitAt( proxy, character::PartySlot::ONE );
  EXPECT_EQ( copied.getMorale(), 2 );
  EXPECT_EQ( copied.getLuck(), -1 );
  EXPECT_EQ( copied.getSize(), 3 );
  EXPECT_EQ( copied.getHealthPool(), ( 3 * copied.getData().health_ ) - 1 );
}

TEST( BattleCharacterProxyTest, proxyArmyChangesDoNotReachCharacter ) {
  Character character = Builder<Character>{}.build();
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 }, character::PartySlot::ONE );
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 2 }, character::PartySlot::TWO );
  const int pikemen_health = unitAt( character, character::PartySlot::ONE ).getHealthPool();
  BattleCharacterProxy proxy{ character };

  proxy.army().getParty()[0]->modifyCurrentHealth( pikemen_health / 2 );
  proxy.army().getParty()[1].reset();
  proxy.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 5 }, character::PartySlot::THREE );

  EXPECT_LT( unitAt( proxy, character::PartySlot::ONE ).getHealthPool(), pikemen_health );
  EXPECT_EQ( proxy.army().getPartyMember( character::PartySlot::TWO ), std::nullopt );
  EXPECT_NE( proxy.army().getPartyMember( character::PartySlot::THREE ), std::nullopt );

  EXPECT_EQ( character.army().getCurrentPartySize(), 2 );
  EXPECT_EQ( unitAt( character, character::PartySlot::ONE ).getHealthPool(), pikemen_health );
  EXPECT_EQ( unitAt( character, character::PartySlot::TWO ).getSize(), 2 );
  EXPECT_EQ( character.army().getPartyMember( character::PartySlot::THREE ), std::nullopt );
}

TEST( BattleCharacterProxyTest, characterArmyChangesDoNotReachProxy ) {
  Character character = Builder<Character>{}.build();
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 }, character::PartySlot::ONE );
  const BattleCharacterProxy proxy{ character };

  character.army().getParty()[0].reset();
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 2 }, character::PartySlot::TWO );

  EXPECT_EQ( proxy.army().getCurrentPartySize(), 1 );
  EXPECT_EQ( unitAt( proxy, character::PartySlot::ONE ).getSize(), 30 );
  EXPECT_EQ( proxy.army().getPartyMember( character::PartySlot::TWO ), std::nullopt );
}

TEST( BattleCharacterProxyTest, copiedProxyHasIndependentArmy ) {
  Character character = Builder<Character>{}.build();
  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = CURRENT_MANA } );
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  const BattleCharacterProxy original{ character };
  BattleCharacterProxy copy{ original };

  copy.army().getParty()[0].reset();

  EXPECT_EQ( &copy.getCharacter(), &character );
  EXPECT_EQ( copy.getCurrentMana(), CURRENT_MANA );
  EXPECT_EQ( copy.army().getCurrentPartySize(), 0 );
  ASSERT_EQ( original.army().getCurrentPartySize(), 1 );
  EXPECT_EQ( unitAt( original, character::PartySlot::ONE ).getSize(), 30 );
}

TEST( BattleCharacterProxyInBattleTest, sidesKeepTheirOwnCharacter ) {
  Character attacker = Builder<Character>{}.setIsUser( true ).build();
  Character defender = Builder<Character>{}.setIsUser( false ).build();
  attacker.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 } );
  defender.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 2 } );
  const Battle battle{ attacker, defender, Terrain::GRASS };

  EXPECT_EQ( &battle.getCharacterProxy( Battle::Side::ATTACKER ).getCharacter(), &attacker );
  EXPECT_EQ( &battle.getCharacterProxy( Battle::Side::DEFENDER ).getCharacter(), &defender );
  EXPECT_TRUE( battle.getCharacterProxy( Battle::Side::ATTACKER ).isUser() );
  EXPECT_FALSE( battle.getCharacterProxy( Battle::Side::DEFENDER ).isUser() );
}

TEST( BattleCharacterProxyInBattleTest, lossesStayInProxy ) {
  Character attacker = Builder<Character>{}.build();
  Character defender = Builder<Character>{}.build();
  attacker.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 100 } );
  defender.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 1 } );
  defender.army().recruitUnitStack( UnitStack{ CastleUnitType::SWORDSMAN, 4 } );
  Battle battle{ attacker, defender, Terrain::GRASS };

  battle.attack( battle.getArmy( Battle::Side::ATTACKER )[0], battle.getArmy( Battle::Side::DEFENDER )[0] );

  const BattleCharacterProxy& proxy = battle.getCharacterProxy( Battle::Side::DEFENDER );
  EXPECT_EQ( proxy.army().getPartyMember( character::PartySlot::ONE ), std::nullopt );
  EXPECT_EQ( proxy.army().getCurrentPartySize(), 1 );
  EXPECT_EQ( defender.army().getCurrentPartySize(), 2 );
  EXPECT_EQ( unitAt( defender, character::PartySlot::ONE ).getSize(), 1 );
  EXPECT_FALSE( battle.isFinished() );
}

TEST( BattleCharacterProxyInBattleTest, copiedBattleDoesNotShareProxies ) {
  Character attacker = Builder<Character>{}.build();
  Character defender = Builder<Character>{}.build();
  attacker.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 100 } );
  defender.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 1 } );
  const Battle original{ attacker, defender, Terrain::GRASS };
  Battle copy{ original };

  ASSERT_NE( copy.getUnitInAction(), nullptr );
  EXPECT_NE( copy.getUnitInAction(), original.getUnitInAction() );
  EXPECT_TRUE( copy.getCharacterProxy( Battle::Side::ATTACKER ).army().containsInParty( *copy.getUnitInAction() ) );

  copy.attack( copy.getArmy( Battle::Side::ATTACKER )[0], copy.getArmy( Battle::Side::DEFENDER )[0] );

  EXPECT_EQ( copy.getState(), battle::State::WIN_ATTACKER );
  EXPECT_EQ( copy.getCharacterProxy( Battle::Side::DEFENDER ).army().getCurrentPartySize(), 0 );
  EXPECT_FALSE( original.isFinished() );
  ASSERT_EQ( original.getCharacterProxy( Battle::Side::DEFENDER ).army().getCurrentPartySize(), 1 );
  EXPECT_EQ( original.getUnitFromCoords( { 14, 0 } ), &original.getArmy( Battle::Side::DEFENDER )[0].get() );
}

TEST( BattleCharacterProxyWriteBackTest, characterTakesOverProxyArmy ) {
  Character character = Builder<Character>{}.build();
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::PIKEMAN, 30 }, character::PartySlot::ONE );
  character.army().recruitUnitStack( UnitStack{ CastleUnitType::ANGEL, 2 }, character::PartySlot::TWO );
  BattleCharacterProxy proxy{ character };
  proxy.army().getParty()[0].reset();
  proxy.army().getParty()[1]->modifyCurrentHealth( 1 );
  const int angels_health = unitAt( proxy, character::PartySlot::TWO ).getHealthPool();

  character.replaceArmy( proxy.army() );

  EXPECT_EQ( character.army().getPartyMember( character::PartySlot::ONE ), std::nullopt );
  EXPECT_EQ( character.army().getCurrentPartySize(), 1 );
  EXPECT_EQ( unitAt( character, character::PartySlot::TWO ).getHealthPool(), angels_health );
  EXPECT_EQ( proxy.army().getCurrentPartySize(), 1 );
}

TEST( BattleCharacterProxyWriteBackTest, spendingAvailableManaReducesCurrentMana ) {
  Character character = Builder<Character>{}.build();
  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = CURRENT_MANA } );

  EXPECT_EXIT(
      {
        character.stats().spendMana( 10 );
        const auto& mana = character.stats().getMana();
        std::exit( mana.current_mana_ == CURRENT_MANA - 10 && mana.max_mana_ == MAX_MANA ? EXIT_SUCCESS
                                                                                         : EXIT_FAILURE );
      },
      testing::ExitedWithCode( EXIT_SUCCESS ), "" );
}

TEST( BattleCharacterProxyWriteBackTest, spendingNoManaIsAllowed ) {
  Character character = Builder<Character>{}.build();
  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = CURRENT_MANA } );

  EXPECT_EXIT(
      {
        character.stats().spendMana( 0 );
        std::exit( character.stats().getMana().current_mana_ == CURRENT_MANA ? EXIT_SUCCESS : EXIT_FAILURE );
      },
      testing::ExitedWithCode( EXIT_SUCCESS ), "" );
}

TEST( BattleCharacterProxyWriteBackTest, spendingMoreManaThanAvailableAborts ) {
  Character character = Builder<Character>{}.build();
  setMana( character, { .max_mana_ = MAX_MANA, .current_mana_ = CURRENT_MANA } );

  EXPECT_EXIT( character.stats().spendMana( CURRENT_MANA + 1 ), testing::KilledBySignal( SIGABRT ), "" );
}
