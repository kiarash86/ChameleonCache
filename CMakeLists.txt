cmake_minimum_required(VERSION 3.16)
project(ChameleonCache VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHAM_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(CHAM_BUILD_TESTS "Build automated tests" ON)

add_library(cham_options INTERFACE)
target_compile_options(cham_options INTERFACE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)
if(CHAM_SANITIZE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cham_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(cham_options INTERFACE -fsanitize=address,undefined)
endif()

add_library(cham_core INTERFACE)
target_include_directories(cham_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(cham_core INTERFACE cham_options)
add_library(cham_adaptive INTERFACE)
target_link_libraries(cham_adaptive INTERFACE cham_core)
add_library(cham_workload INTERFACE)
target_link_libraries(cham_workload INTERFACE cham_core cham_adaptive)
add_library(cham_cli INTERFACE)
target_link_libraries(cham_cli INTERFACE cham_workload cham_adaptive cham_core)

add_executable(chameleon src/main.cpp)
target_link_libraries(chameleon PRIVATE cham_cli)

if(CHAM_BUILD_TESTS)
    enable_testing()

    # NDEBUG-safe: tests use CHECK() from tests/helpers/check.hpp, not assert().
    function(cham_add_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE cham_core)
        target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    cham_add_test(cham_dll_tests   tests/core/doubly_linked_list_test.cpp)
    cham_add_test(cham_fifo_tests  tests/core/fifo_cache_test.cpp)
    cham_add_test(cham_lru_tests   tests/core/lru_cache_test.cpp)
    cham_add_test(cham_model_tests tests/core/cache_model_test.cpp)
    cham_add_test(cham_switch_tests tests/core/policy_switch_test.cpp)
    cham_add_test(cham_lfu_tests   tests/core/lfu_cache_test.cpp)
    cham_add_test(cham_lfu_model_tests tests/core/lfu_model_test.cpp)
endif()
