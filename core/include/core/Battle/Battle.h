#pragma once
// Autor: Tomasz Naszkowski
/* Zawartość klasy battle:
  - Klasa Battle odpowiada za zarządzanie bitwą pomiędzy dwoma armiami.
  - Zawiera metody do atakowania jednostek, zarządzania kolejnością jednostek w bitwie.
*/
#include <cassert>
#include <functional>
#include <memory>
#include <vector>

#include <engine/model/IGame/Coords.h>

#include "core/Battle/BattleField.h"
#include "core/Battle/TileObject.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "core/Unit/UnitStack.h"

class MoveFactory;
class Character;
class UnitStack;
class GridTile;
class Visitor;

namespace battle {

enum class State : char {
  PREPPING,
  DEFENDING,
  MOVING,
  ATTACKING,
  WAITING,
  //   CASTING_SPELL,
  //   SELECTING_TARGET
  WIN_ATTACKER,
  WIN_DEFENDER
};
enum class StrikeResult : char { TARGET_SURVIVED, TARGET_DIED, BATTLE_FINISHED };

};  // namespace battle

class Battle : public std::enable_shared_from_this<Battle> {
 private:
  battle::State state_ = battle::State::PREPPING;
  std::shared_ptr<BattleField> battlefield_;
  std::shared_ptr<Character> attacker_;
  std::shared_ptr<Character> defender_;
  int round_counter_ = 0;
  bool attacker_threw_spell_;
  bool defender_threw_spell_;
  bool unit_in_action_moved_ = false;

  std::vector<std::reference_wrapper<UnitStack>> round_queue_;
  std::vector<std::reference_wrapper<UnitStack>> waited_in_round_;
  void setAttackingArmy();
  void setDefendingArmy();
  int setUnitInQueue( UnitStack& unit );
  void createObstacles();
  void nextRound();
  UnitStack* unit_in_action_ = nullptr;
  std::vector<game::state::transition::UserCommand> possible_moves_;

  bool is_minimax_ = false;

  [[nodiscard]] bool isMoveLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool isAttackLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool isWaitLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool hasUnitWaited( const UnitStack& unit ) const noexcept;

  [[nodiscard]] bool areUnitsAdjacent( const UnitStack& a, const UnitStack& b ) const noexcept;
  [[nodiscard]] bool canUnitCounterAttack( const UnitStack& attacker, const UnitStack& defender ) const noexcept;
  [[nodiscard]] battle::StrikeResult resolveStrike( UnitStack& attacker, UnitStack& defender, bool deterministic );

 public:
  friend MoveFactory;
  Battle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background );
  Battle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background,
          bool is_minimax );
  Battle( const Battle& ) = default;
  Battle( Battle&& ) = default;
  Battle& operator=( const Battle& ) = default;
  Battle& operator=( Battle&& ) = default;
  ~Battle() = default;

  [[nodiscard]] battle::State getState() const;
  [[nodiscard]] bool setUnit( UnitStack& unit_stack, CoordPair new_coords );
  [[nodiscard]] bool killUnit( UnitStack& unit_stack_to_kill );
  void setBattleState( battle::State state );
  bool move( UnitStack& unit_stack, CoordPair new_coords );
  bool attack( UnitStack& attacker, UnitStack& defender );
  bool deterministicAttack( UnitStack& attacker, UnitStack& defender );

  [[nodiscard]] bool isUnitBlocked( const UnitStack& ) const noexcept;
  [[nodiscard]] bool isLegalCommand( const game::state::transition::BattleCommand& ) const noexcept;

  [[nodiscard]] std::shared_ptr<BattleField> getBattlefield() const noexcept;
  [[nodiscard]] std::shared_ptr<BattleField> getBattlefield() noexcept;
  [[nodiscard]] std::shared_ptr<Character> getAttacker() const;
  [[nodiscard]] std::shared_ptr<Character> getDefender() const;
  [[nodiscard]] int getRoundCounter() const;
  [[nodiscard]] const UnitStack* getUnitFromCoords( CoordPair coords ) const noexcept;
  [[nodiscard]] UnitStack* getUnitFromCoords( CoordPair coords ) noexcept;
  [[nodiscard]] bool hasAttackerThrownSpell() const;
  [[nodiscard]] bool hasDefenderThrownSpell() const;
  [[nodiscard]] bool hasUnitInActionMoved() const noexcept;
  [[nodiscard]] bool hasUnitInActionWaited() const noexcept;
  bool waitUnitInAction() noexcept;
  void nextUnit();
  [[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> getAttackingArmy() const;
  [[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> getDefendingArmy() const;
  [[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> getUnitsInBattle() const;
  [[nodiscard]] std::vector<std::reference_wrapper<UnitStack>> getUnitsInBattleSortedToPrint() const;
  // [[nodiscard]] const std::vector<std::reference_wrapper<UnitStack>> getRoundQueue() const;
  [[nodiscard]] const UnitStack* getUnitInAction() const noexcept;
  [[nodiscard]] UnitStack* getUnitInAction() noexcept;
  [[nodiscard]] std::vector<game::state::transition::UserCommand> getPossibleMoves() const noexcept;
  void setPossibleMoves( std::vector<game::state::transition::UserCommand> ) noexcept;
  [[nodiscard]] bool isSameArmy( const UnitStack& unit1, const UnitStack& unit2 ) const;
  [[nodiscard]] bool isAIMove() const;
  void forceUnplaceUnitStacks();
  void forcePlaceUnitStack( UnitStack& unit_stack, CoordPair new_coords );
  [[nodiscard]] bool isFinished() const noexcept;
  [[nodiscard]] std::shared_ptr<Battle> copy();
};