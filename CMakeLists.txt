cmake_minimum_required(VERSION 3.16)
project(ChameleonCache VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CHAM_SANITIZE "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(CHAM_BUILD_TESTS "Build automated tests" ON)
option(CHAM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(CHAM_BUILD_GUI "Build the Qt Widgets GUI (needs Qt5 or Qt6)" OFF)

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

if(CHAM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---- GUI (Qt Widgets), optional: cmake -S . -B build -DCHAM_BUILD_GUI=ON ----
if(CHAM_BUILD_GUI)
    find_package(Qt6 COMPONENTS Widgets QUIET)
    if(NOT Qt6_FOUND)
        find_package(Qt5 REQUIRED COMPONENTS Widgets)
    endif()

    set(CMAKE_AUTOMOC ON)

    add_executable(cham_gui
        src/web/gui_main.cpp
        src/web/main_window.cpp
        include/cham/web/main_window.hpp)

    # the GUI uses the same libraries as the CLI (no copied sources)
    target_include_directories(cham_gui PRIVATE include)
    target_compile_features(cham_gui PRIVATE cxx_std_17)
    target_link_libraries(cham_gui PRIVATE cham_adaptive cham_workload cham_core)

    if(Qt6_FOUND)
        target_link_libraries(cham_gui PRIVATE Qt6::Widgets)
    else()
        target_link_libraries(cham_gui PRIVATE Qt5::Widgets)
    endif()
endif()
