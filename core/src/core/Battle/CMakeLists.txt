add_library(Battle SHARED
    Battle.cc
    BattleCharacterProxy.cc
    Battlefield.cc
)

target_include_directories(Battle PRIVATE
)

target_link_libraries(Battle PUBLIC
    Character
    Unit
)

target_link_libraries(Battle PRIVATE
)