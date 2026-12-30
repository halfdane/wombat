find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_test(
    NAME spec-traceability
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/scripts/check-traceability.py
)
