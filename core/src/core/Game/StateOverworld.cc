

#include "core/Game/StateOverworld.h"

#include <cassert>
#include <exception>
#include <iostream>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

#include "aux/DiscardReturn.hpp"
#include "aux/Err.hpp"
#include "aux/Overload.hpp"
#include "aux/_NotImplementedException.hpp"
#include "core/Game/Context.h"
#include "core/Game/StateTransition.hpp"
#include "core/Game/SystemCommand.h"
#include "core/Game/UserCommand.hpp"
#include "core/Misc/ProjectLib.h"
#include "core/WorldMap/WorldMap.h"
#include "engine/Graphics/IRVisitor.h"
#include "engine/IGame/IState.h"
#include "engine/LoadAndSaveTools/MapLoader.h"

/* ==== @PUBLIC ==== */

// NOLINTNEXTLINE(readability-named-parameter)
game::StateOverworld::StateOverworld( CtorKey, WorldMap&& world_map ) noexcept : map_( std::move( world_map ) ) {
}

[[nodiscard]] bool game::StateOverworld::isCommandForThisState(
    const game::state::transition::UserCommand& command ) const noexcept {
  return std::holds_alternative<state::transition::WorldMapCommand>( command.command_ );
}

[[nodiscard]] bool game::StateOverworld::isCommandForThisState(
    const state::transition::SystemCommand& command ) const noexcept {
  return std::holds_alternative<state::transition::WorldMapSystemCommand>( command.command_ );
}

[[nodiscard]] game::StateOverworld game::StateOverworld::create() noexcept {
  return game::StateOverworld{ CtorKey{}, MapLoader{}.load( WORLD_MAP_INPUT_PATH ) };
}

[[nodiscard]] std::unique_ptr<game::state::IState> game::StateOverworld::createUniqueptr() noexcept {
  return std::make_unique<game::StateOverworld>( CtorKey{}, MapLoader{}.load( WORLD_MAP_INPUT_PATH ) );
}

[[nodiscard]] std::vector<game::state::transition::UserCommand> game::StateOverworld::legalCommands() const noexcept {
  err::raise<NotImplementedException>();
}

game::state::transition::StateTransition game::StateOverworld::applyCommand(
    const game::state::transition::UserCommand& command, game::Context& ) noexcept {
  if ( !isCommandForThisState( command ) ) {
    return state::transition::NoTransition{};
  }
  return std::visit(
      Overload{ [&]( const state::transition::MoveCharacter& mc ) -> state::transition::StateTransition {
                 try {
                   return map_.moveMapObject( mc.source_, mc.destination_ );
                 } catch ( const std::exception& e ) {
                   std::cout << e.what() << '\n';
                   return state::transition::NoTransition{};
                 }
               },
                []( const auto& ) -> state::transition::StateTransition { return state::transition::NoTransition{}; } },
      std::get<state::transition::WorldMapCommand>( command.command_ ) );
}

[[nodiscard]] bool game::StateOverworld::isLegalCommand( const game::state::transition::UserCommand& ) const noexcept {
  err::raise<NotImplementedException>();
}

void game::StateOverworld::applySystemCommand( const state::transition::SystemCommand& command,
                                               game::Context& context ) noexcept {
  if ( !isCommandForThisState( command ) ) {
    return;
  }
  // game command is to apply the state transition not recieve it
  std::visit( Overload{ [&]( const state::transition::MoveMapObject& mmo ) {
                         DISCARD_RETURN()
                         map_.moveMapObject( mmo.from_, mmo.to_ );
                       },
                        [&]( const state::transition::EraseTile& et ) { map_.resetMapObject( et.desitnation_ ); },
                        [&]( const state::transition::PlaceCharacter& pc ) {
                          auto character = context.findCharacterById( pc.character_id_ );
                          map_.setMapObject( pc.destination_, std::move( character ) );
                        } },
              std::get<state::transition::WorldMapSystemCommand>( command.command_ ) );
}

void game::StateOverworld::accept( IRVisitor& v ) const noexcept {
  v.visit( *this );
}

[[nodiscard]] const WorldMap& game::StateOverworld::viewMap() const noexcept {
  return map_;
}
