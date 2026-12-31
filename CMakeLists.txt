cmake_minimum_required(VERSION 3.16)
project(verlet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Use SFML 2.6 if it's installed, otherwise download and build it. SFML 3 has a
# different API, so it doesn't count
find_package(SFML 2.6 COMPONENTS graphics window system QUIET)
if(SFML_FOUND)
    message(STATUS "Using the installed SFML: ${SFML_DIR}")
else()
    message(STATUS "SFML 2.6 isn't installed, downloading it")
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(BUILD_SHARED_LIBS OFF)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SFML URL https://github.com/SFML/SFML/archive/refs/tags/2.6.2.tar.gz
        URL_HASH SHA256=15ff4d608a018f287c6a885db0a2da86ea389e516d2323629e4d4407a7ce047f)
    FetchContent_MakeAvailable(SFML)
endif()

# Put everything directly in the build folder, even with Visual Studio
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}>")

function(add_verlet_executable name source)
    add_executable(${name} ${source})
    target_include_directories(${name} PRIVATE src)
    target_compile_definitions(${name} PRIVATE VERLET_ROOT="${CMAKE_SOURCE_DIR}")
    target_link_libraries(${name} PRIVATE sfml-graphics sfml-window sfml-system)
    if(NOT MSVC)
        target_compile_options(${name} PRIVATE -Wall -Wextra)
    endif()
endfunction()

add_verlet_executable(verlet src/main.cpp)
add_verlet_executable(verlet-test tests/test.cpp)
add_verlet_executable(verlet-benchmark tests/benchmark.cpp)

# Run a demo, from the folder that has the assets
set(DEMO "" CACHE STRING "The demo that the run target starts")
add_custom_target(run
    COMMAND verlet ${DEMO}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    USES_TERMINAL)

enable_testing()
add_test(NAME verlet-test COMMAND verlet-test)
