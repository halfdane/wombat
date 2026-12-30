function(wombat_add_sync_test name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE wombatsync Qt6::Test)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

wombat_add_sync_test(tst_file_load)
wombat_add_sync_test(tst_file_watch)
wombat_add_sync_test(tst_file_save)
