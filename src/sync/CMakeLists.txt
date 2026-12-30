add_library(wombatsync STATIC
    diskaccess.cpp
    todofile.cpp
)

target_link_libraries(wombatsync PUBLIC wombatcore Qt6::Core KF6::CoreAddons)
target_include_directories(wombatsync PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
