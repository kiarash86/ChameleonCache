# Unit tests: each one is a plain executable that CTest runs
# (cmake --build build && ctest --test-dir build --output-on-failure).
#
# Tests use CHECK() from helpers/check.hpp instead of assert(), so they also fail in
# Release builds, where NDEBUG removes every assert().

function(cham_add_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE cham_core)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

cham_add_test(cham_list_tests       core/doubly_linked_list_test.cpp)
cham_add_test(cham_fifo_tests       core/fifo_cache_test.cpp)
cham_add_test(cham_lru_tests        core/lru_cache_test.cpp)
cham_add_test(cham_lfu_tests        core/lfu_cache_test.cpp)
cham_add_test(cham_switch_tests     core/policy_switch_test.cpp)
cham_add_test(cham_edge_tests       core/edge_cases_test.cpp)
cham_add_test(cham_alloc_tests      core/alloc_test.cpp)
cham_add_test(cham_model_tests      core/cache_model_test.cpp)
cham_add_test(cham_lfu_model_tests  core/lfu_model_test.cpp)
cham_add_test(cham_ring_buffer_tests adaptive/test_ring_buffer.cpp)
target_link_libraries(cham_ring_buffer_tests PRIVATE cham_adaptive)

cham_add_test(cham_policy_evaluator_tests adaptive/test_policy_evaluator.cpp)
target_link_libraries(cham_policy_evaluator_tests PRIVATE cham_adaptive)

cham_add_test(cham_adaptive_cache_tests adaptive/test_adaptive_cache.cpp)
target_link_libraries(cham_adaptive_cache_tests PRIVATE cham_adaptive)

cham_add_test(cham_adaptive_alloc_tests adaptive/test_adaptive_alloc.cpp)
target_link_libraries(cham_adaptive_alloc_tests PRIVATE cham_adaptive)

cham_add_test(cham_replayer_tests workload/test_replayer.cpp)
target_link_libraries(cham_replayer_tests PRIVATE cham_workload)

cham_add_test(cham_workload_io_tests workload/test_workload_io.cpp)
target_link_libraries(cham_workload_io_tests PRIVATE cham_workload)

cham_add_test(cham_workload_generator_tests workload/test_workload_generator.cpp)
target_link_libraries(cham_workload_generator_tests PRIVATE cham_workload)

cham_add_test(cham_comparison_report_tests report/test_comparison_report.cpp)
target_link_libraries(cham_comparison_report_tests PRIVATE cham_report)

cham_add_test(cham_command_parser_tests cli/test_command_parser.cpp)
target_link_libraries(cham_command_parser_tests PRIVATE cham_cli)

cham_add_test(cham_command_handler_tests cli/test_command_handler.cpp)
target_link_libraries(cham_command_handler_tests PRIVATE cham_cli)

cham_add_test(cham_replay_command_tests cli/test_replay_command.cpp)
target_link_libraries(cham_replay_command_tests PRIVATE cham_cli)

cham_add_test(cham_mode_command_tests cli/test_mode_command.cpp)
target_link_libraries(cham_mode_command_tests PRIVATE cham_cli)

cham_add_test(cham_compare_command_tests cli/test_compare_command.cpp)
target_link_libraries(cham_compare_command_tests PRIVATE cham_cli)

cham_add_test(cham_create_stats_tests cli/test_create_stats.cpp)
target_link_libraries(cham_create_stats_tests PRIVATE cham_cli)

cham_add_test(cham_display_seed_tests cli/test_display_seed.cpp)
target_link_libraries(cham_display_seed_tests PRIVATE cham_cli)

cham_add_test(cham_mode_adaptive_tests cli/test_mode_adaptive.cpp)
target_link_libraries(cham_mode_adaptive_tests PRIVATE cham_cli)

cham_add_test(cham_input_errors_tests cli/test_input_errors.cpp)
target_link_libraries(cham_input_errors_tests PRIVATE cham_cli)

cham_add_test(cham_lfu_cli_tests cli/test_lfu_cli.cpp)
target_link_libraries(cham_lfu_cli_tests PRIVATE cham_cli)

cham_add_test(cham_zipf_workload_tests cli/test_zipf_workload.cpp)
target_link_libraries(cham_zipf_workload_tests PRIVATE cham_cli)

# The real program in script mode (src/main.cpp): the commands of a file are run without
# a prompt, and a missing file is an error (exit code 1).
add_test(NAME cham_cli_script
         COMMAND chameleon ${CMAKE_CURRENT_SOURCE_DIR}/cli/smoke_script.txt)
set_tests_properties(cham_cli_script PROPERTIES
    PASS_REGULAR_EXPRESSION "HIT: hello world.*Hits: 1.*Goodbye!")

add_test(NAME cham_cli_missing_script COMMAND chameleon no_such_script_file.txt)
set_tests_properties(cham_cli_missing_script PROPERTIES WILL_FAIL TRUE)

# The logic of the local web page (the same commands as the buttons of the page).
cham_add_test(cham_web_app_tests web/test_web_app.cpp)
target_link_libraries(cham_web_app_tests PRIVATE cham_web)
