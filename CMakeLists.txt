cmake_minimum_required(VERSION 3.21)
project(VantaMenuKaizFaqV1 VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable")
endif()

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/MenuOverlay.cpp
    src/HudOverlay.cpp
    src/CheatIndicator.cpp
    src/HitboxTrail.cpp
    src/GameplayHooks.cpp
    src/MenuBackgrounds.cpp
)

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME}
    EXPORTS
    BINDINGS
)
