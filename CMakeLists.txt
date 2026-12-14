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
        target_compile_options(cham_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(cham_options INTERFACE -fsanitize=address,undefined)
    endif()
endif()

add_library(cham_core INTERFACE)
target_include_directories(cham_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(cham_core INTERFACE cham_options)
add_library(cham_adaptive INTERFACE)
target_link_libraries(cham_adaptive INTERFACE cham_core)




add_library(cham_workload INTERFACE)

target_sources(cham_workload INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/workload/workload_replayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/workload/workload_io.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/workload/replayer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/workload/workload_generator.cpp


)

target_link_libraries(cham_workload INTERFACE cham_core cham_adaptive)



add_library(cham_cli INTERFACE)

target_sources(cham_cli INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cli/command_parser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cli/command_handler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/cli/repl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/report/comparison_report.cpp
)

target_link_libraries(cham_cli INTERFACE
    cham_workload
    cham_adaptive
    cham_core
)




add_executable(chameleon src/main.cpp)
target_link_libraries(chameleon PRIVATE cham_cli)

if(CHAM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
