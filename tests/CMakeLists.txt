find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_subdirectory(core)
add_subdirectory(sync)

option(WOMBAT_FUZZ "Build libFuzzer targets (requires clang)" OFF)
if(WOMBAT_FUZZ)
    add_subdirectory(fuzz)
endif()

add_test(
    NAME spec-traceability
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/check-traceability.py
)
