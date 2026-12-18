cmake_minimum_required(VERSION 3.16)
project(ChameleonCache VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHAM_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(CHAM_BUILD_TESTS "Build automated tests" ON)
option(CHAM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(cham_options INTERFACE)

# MATCHES also covers AppleClang, whose compiler id is "AppleClang", not "Clang".
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(cham_options INTERFACE -Wall -Wextra -Wpedantic)

    if(CHAM_WARNINGS_AS_ERRORS)
        target_compile_options(cham_options INTERFACE -Werror)
    endif()

    if(CHAM_SANITIZE)
        target_compile_options(cham_options INTERFACE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(cham_options INTERFACE
            -fsanitize=address,undefined
        )
    endif()
endif()

add_library(cham_core INTERFACE)
target_include_directories(cham_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(cham_core INTERFACE cham_options)

# Adaptive module
add_library(cham_adaptive STATIC
    src/adaptive/ringbuffer.cpp
    src/adaptive/policy_evaluator.cpp
    src/adaptive/adaptive_cache.cpp
)
target_link_libraries(cham_adaptive PUBLIC cham_core)

add_library(cham_workload STATIC
    src/workload/workload_io.cpp
    src/workload/replayer.cpp
    src/workload/workload_generator.cpp
)
target_link_libraries(cham_workload PUBLIC cham_core cham_adaptive)

add_library(cham_report STATIC
    src/report/comparison_report.cpp
)
target_link_libraries(cham_report PUBLIC cham_core)

add_library(cham_cli STATIC
    src/cli/command_parser.cpp
    src/cli/command_handler.cpp
)
target_link_libraries(cham_cli PUBLIC cham_workload cham_adaptive cham_core cham_report)

add_executable(chameleon src/main.cpp)
target_link_libraries(chameleon PRIVATE cham_cli)
# Experiment of the adaptive policy: FIFO vs LRU vs Adaptive, effect of W and E
add_executable(adaptive_experiment scripts/adaptive_experiment.cpp)
target_link_libraries(adaptive_experiment PRIVATE cham_adaptive)

add_executable(plot_results scripts/plot_results.cpp)
target_link_libraries(plot_results PRIVATE cham_options)

# Local web page (GUI): cham_server serves the folder web/ and runs the real cache.
# No extra library is needed (only the sockets of the system).
add_library(cham_web STATIC
    src/web/web_app.cpp
    src/web/http_server.cpp
)
target_link_libraries(cham_web PUBLIC cham_workload cham_adaptive cham_core)
if(WIN32)
    target_link_libraries(cham_web PUBLIC ws2_32)
endif()

add_executable(cham_server src/web/server_main.cpp)
target_link_libraries(cham_server PRIVATE cham_web)
target_compile_definitions(cham_server PRIVATE CHAM_WEB_DIR="${CMAKE_CURRENT_SOURCE_DIR}/web")

if(CHAM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
