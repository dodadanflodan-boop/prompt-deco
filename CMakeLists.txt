cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(PromptDeco VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/DecoPopup.cpp
    src/Editor.cpp
    src/Ai.cpp
    src/engine/Decorator.cpp
    src/engine/Themes.cpp
    src/engine/Art.cpp
    src/engine/Demon.cpp
    src/engine/Frost.cpp
    src/engine/Mono.cpp
    src/engine/Nature.cpp
    src/engine/Radiant.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK is not set. Run 'geode sdk install' first.")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})
