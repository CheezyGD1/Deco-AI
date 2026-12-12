cmake_minimum_required(VERSION 3.21)

# Set Apple architecture before project() so compiler detection uses arm64 on iOS.
if(CMAKE_SYSTEM_NAME STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "iOS architectures" FORCE)
endif()

project(DECO_AI VERSION 1.0.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

# Android ABI selection is controlled by the Geode build action/toolchain.
if(NOT DEFINED ENV{GEODE_SDK} OR "$ENV{GEODE_SDK}" STREQUAL "")
    message(FATAL_ERROR "Unable to find Geode SDK. Set GEODE_SDK to the SDK directory.")
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

if(NOT SOURCES)
    message(FATAL_ERROR "No source files were found in src/.")
endif()

add_library(${PROJECT_NAME} SHARED ${SOURCES})
add_subdirectory("$ENV{GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode")
setup_geode_mod(${PROJECT_NAME})
