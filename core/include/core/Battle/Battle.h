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

class Battle : public std::enable_shared_from_this<Battle> {
 private:
  battle::State state_ = battle::State::PREPPING;
  BattleField battlefield_;
  std::shared_ptr<Character> attacker_;
  std::shared_ptr<Character> defender_;
  int round_counter_ = 0;
  bool attacker_threw_spell_;
  bool defender_threw_spell_;

  std::vector<std::reference_wrapper<UnitStack>> round_queue_;
  UnitStack* unit_in_action_ = nullptr;
  std::vector<game::state::transition::UserCommand> possible_moves_;
  bool is_minimax_ = false;

  void setAttackingArmy();
  void setDefendingArmy();
  int setUnitInQueue( UnitStack& unit );
  void createObstacles();
  void nextRound();

  [[nodiscard]] bool isMoveLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool isAttackLegal( const game::state::transition::BattleCommand& ) const noexcept;
  [[nodiscard]] bool isWaitLegal( const game::state::transition::BattleCommand& ) const noexcept;

 public:
  [[nodiscard]] Battle( const Battle& ) noexcept = default;
  [[nodiscard]] Battle( Battle&& ) noexcept = default;
  [[nodiscard]] Battle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background );
  [[nodiscard]] Battle( std::shared_ptr<Character> attacker, std::shared_ptr<Character> defender, Terrain background,
                        bool is_minimax );
  ~Battle() noexcept = default;
  Battle& operator=( const Battle& ) = delete;
  Battle& operator=( Battle&& ) = delete;

  [[nodiscard]] battle::State getState() const;
  [[nodiscard]] bool setUnit( UnitStack& unit_stack, CoordPair new_coords );
  [[nodiscard]] bool killUnit( UnitStack& dead_unit_to_kill );
  void setBattleState( battle::State state );
  bool move( UnitStack& unit_stack, CoordPair new_coords );
  bool attack( UnitStack& attacker, UnitStack& defender );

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