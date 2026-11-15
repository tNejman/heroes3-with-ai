#pragma once
// Autor: Tomasz Naszkowski
/* Zawartość klasy Game:
    - Klasa Game odpowiada za zarządzanie grą, w tym za mapę świata, graczy i frakcje.
    - Zawiera metody do inicjalizacji gry, dodawania graczy i frakcji oraz zarządzania rozgrywką.
*/

#include <memory>
#include <vector>

#include <engine/model/IGame/IGame.h>
#include <engine/model/IGame/IState.h>

#include "core/Algorithms/MinimaxAI.h"
#include "core/Game/Context.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/UserCommand.hpp"
#include "core/Player/Player.h"
#include "core/Unit/Faction.hpp"
#include "core/WorldMap/WorldMap.h"

class Game : public game::IGame {
 private:
  game::Context context_;

  std::shared_ptr<MinimaxAI> minimax_;

  [[nodiscard]] game::state::transition::StateTransition handleStateIndependentCommand(
      const game::state::transition::StateIndependentCommand& ) noexcept;
  void handleStateTransition( const game::state::transition::StateTransition& ) noexcept;

  void removeCharactersWithNoUnits();

  void placeCharactersOnWorldMap() noexcept;
  void startBattle( const game::state::transition::RequestBattle& request );

 public:
  [[nodiscard]] Game( std::vector<std::shared_ptr<Player>>&& players, WorldMap&& ) noexcept;
  // TODO add to constructor functionality which initializes preset players

  [[nodiscard]] std::vector<game::state::transition::UserCommand> legalCommands() const noexcept;
  void applyCommand( const game::state::transition::UserCommand& command ) noexcept;
  [[nodiscard]] bool isLegalCommand( const game::state::transition::UserCommand& command ) const noexcept;

  [[nodiscard]] const game::Context& getContext() const noexcept;
};