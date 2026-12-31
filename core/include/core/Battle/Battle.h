#pragma once

#include <cassert>
#include <functional>
#include <memory>
#include <vector>

#include <engine/model/IGame/Coords.h>

#include "core/Battle/BattleCharacterProxy.h"
#include "core/Battle/BattleField.h"
#include "core/Battle/TileObject.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "core/Unit/UnitStack.h"

class Character;
class UnitStack;
class GridTile;
class Visitor;

namespace battle {

enum class State : char {
  PREPPING,  //@Warning remove later possibly
  //   DEFENDING,
  MOVING,
  ATTACKING,
  //   CASTING_SPELL,
  //   SELECTING_TARGET
  WIN_ATTACKER,
  WIN_DEFENDER
};

}  // namespace battle

class Battle {
 public:
  enum class Side : bool { ATTACKER, DEFENDER };

 private:
  battle::State state_ = battle::State::PREPPING;
  BattleField battlefield_;
  BattleCharacterProxy attacker_;
  BattleCharacterProxy defender_;
  int round_counter_ = 0;
  bool attacker_threw_spell_;
  bool defender_threw_spell_;

  std::vector<std::reference_wrapper<UnitStack>> round_queue_;
  UnitStack* unit_in_action_ = nullptr;
  std::vector<game::state::transition::UserCommand> possible_moves_;
  bool is_minimax_ = false;

  void placeAttackingArmyOnGrid() noexcept;
  void placeDefendingArmyOnGrid() noexcept;
  int setUnitInQueue( UnitStack& unit ) noexcept;  // @TODO rename to something like "add unit to queue"
  // void createObstacles();  // @TODO rename to something like "generateRandomObstacles"; then make another method that
  // takes in obstacles and puts them on grid
  void nextRound();

  [[nodiscard]] bool isMoveLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool isAttackLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool isWaitLegal( const game::state::transition::BattleCommand& ) const noexcept;

 public:
  Battle() = delete;
  [[nodiscard]] Battle( const Battle& ) noexcept;
  [[nodiscard]] Battle( Battle&& ) noexcept = delete;
  [[nodiscard]] Battle( const Character& attacker, const Character& defender, Terrain background,
                        bool is_minimax = false ) noexcept;
  ~Battle() noexcept = default;
  Battle& operator=( const Battle& ) = delete;
  Battle& operator=( Battle&& ) = delete;

  [[nodiscard]] battle::State getState() const;
  void setUnitOnBattleField( UnitStack& unit_stack, CoordPair new_coords ) noexcept;
  [[nodiscard]] bool killUnit( UnitStack& dead_unit_to_kill );
  void setBattleState( battle::State state );
  bool move( UnitStack& unit_stack, CoordPair new_coords );
  bool attack( UnitStack& attacker, UnitStack& defender );

  [[nodiscard]] bool isUnitBlocked( const UnitStack& ) const noexcept;
  [[nodiscard]] bool isLegalCommand( const game::state::transition::BattleCommand& ) const noexcept;

  [[nodiscard]] const BattleField& getBattlefield() const noexcept;
  [[nodiscard]] BattleField& getBattlefield() noexcept;
  [[nodiscard]] int getRoundCounter() const noexcept;
  [[nodiscard]] const UnitStack* getUnitFromCoords( CoordPair coords ) const noexcept;
  [[nodiscard]] UnitStack* getUnitFromCoords( CoordPair coords ) noexcept;
  [[nodiscard]] bool hasCharacterThrownSpell( Side ) const noexcept;
  void nextUnit();
  [[nodiscard]] const BattleCharacterProxy& getCharacterProxy( Side ) const noexcept;
  [[nodiscard]] std::vector<std::reference_wrapper<const UnitStack>> getArmy( Side ) const noexcept;
  [[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> getArmy( Side ) noexcept;
  [[nodiscard]] std::vector<std::reference_wrapper<const UnitStack>> getUnitsInBattle() const noexcept;
  [[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> getUnitsInBattle() noexcept;
  [[nodiscard]] const UnitStack* getUnitInAction() const noexcept;
  [[nodiscard]] UnitStack* getUnitInAction() noexcept;
  [[nodiscard]] std::vector<game::state::transition::UserCommand> getPossibleMoves() const noexcept;
  void setPossibleMoves( std::vector<game::state::transition::UserCommand> ) noexcept;
  [[nodiscard]] bool isSameArmy( const UnitStack& unit1, const UnitStack& unit2 ) const;
  [[nodiscard]] Side getUnitSide( const UnitStack& ) const noexcept;
  [[nodiscard]] bool isAIMove() const;
  void forceUnplaceUnitStacks();
  void forcePlaceUnitStack( UnitStack& unit_stack, CoordPair new_coords );
  [[nodiscard]] bool isFinished() const noexcept;
};