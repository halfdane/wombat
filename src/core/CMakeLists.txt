add_library(wombatcore STATIC
    todoline.cpp
    tododocument.cpp
)

target_link_libraries(wombatcore PUBLIC Qt6::Core)
target_include_directories(wombatcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
