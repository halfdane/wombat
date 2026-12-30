add_executable(fuzz_roundtrip fuzz_roundtrip.cpp)
target_compile_options(fuzz_roundtrip PRIVATE -fsanitize=fuzzer,address,undefined)
target_link_options(fuzz_roundtrip PRIVATE -fsanitize=fuzzer,address,undefined)
target_link_libraries(fuzz_roundtrip PRIVATE wombatcore)
