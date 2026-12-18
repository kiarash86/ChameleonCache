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
<<<<<<< HEAD
=======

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
>>>>>>> origin/main
