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


function(cham_add_workload_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE cham_workload)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

cham_add_workload_test(cham_workload_tests workload/workload_replayer_test.cpp)

cham_add_workload_test(cham_workload_io_tests workload/workload_io_test.cpp)


cham_add_workload_test(cham_replayer_tests workload/replayer_test.cpp)


cham_add_workload_test(cham_workload_generator_tests workload/workload_generator_test.cpp)


add_executable(cham_command_parser_tests
    cli/command_parser_test.cpp
    ${PROJECT_SOURCE_DIR}/src/cli/command_parser.cpp
)

target_include_directories(cham_command_parser_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME cham_command_parser_tests
 
        COMMAND cham_command_parser_tests)



        
add_executable(cham_comparison_report_tests
    report/comparison_report_test.cpp
    ${PROJECT_SOURCE_DIR}/src/report/comparison_report.cpp
)

target_link_libraries(cham_comparison_report_tests PRIVATE cham_core)

target_include_directories(cham_comparison_report_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME cham_comparison_report_tests
         COMMAND cham_comparison_report_tests)