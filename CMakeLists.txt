cmake_minimum_required(VERSION 3.28)
project(hollowkin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Download the pinned engine (memory pools) unless a local checkout is supplied.
set(GEF_ENGINE_DIR "" CACHE PATH
    "Optional local GEF_engine checkout compatible with the pinned commit")
set(ENGINE_BUILD_TESTS OFF CACHE BOOL "Build engine tests" FORCE)
if(GEF_ENGINE_DIR)
    get_filename_component(GAME_ENGINE_SOURCE_DIR "${GEF_ENGINE_DIR}" ABSOLUTE
        BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT EXISTS "${GAME_ENGINE_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "GEF_engine not found at: ${GAME_ENGINE_SOURCE_DIR}\n"
            "Correct -DGEF_ENGINE_DIR=/absolute/path/to/GEF_engine, or use "
            "-DGEF_ENGINE_DIR= to download the pinned engine automatically.")
    endif()
else()
    include(FetchContent)
    FetchContent_Declare(gef_engine
        GIT_REPOSITORY https://github.com/ShounakDeshmukh/GEF_engine.git
        GIT_TAG 906d395ea0db7906c4016bd0b0a64f55a001de46 # main after PR #28 (memory pools; same tree as cbcc806)
        SYSTEM
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(gef_engine)
    set(GAME_ENGINE_SOURCE_DIR "${gef_engine_SOURCE_DIR}")
endif()
foreach(feature IN ITEMS engine/events/eventManager.hpp engine/memory/objectAllocator.hpp)
    if(NOT EXISTS "${GAME_ENGINE_SOURCE_DIR}/include/${feature}")
        message(FATAL_ERROR
            "Required engine headers are missing: ${feature}\n"
            "Use the pinned GEF_engine commit or a compatible checkout with "
            "-DGEF_ENGINE_DIR=/path/to/GEF_engine, or clear "
            "-DGEF_ENGINE_DIR= to download the pinned release.")
    endif()
endforeach()
set(GAME_HUD_FONT "${GAME_ENGINE_SOURCE_DIR}/examples/hello_entity/assets/SuperBouncer.ttf")
if(NOT EXISTS "${GAME_HUD_FONT}")
    message(FATAL_ERROR
        "HUD font not found at: ${GAME_HUD_FONT}\n"
        "Use a complete engine checkout, including examples/hello_entity/assets.")
endif()
if(GEF_ENGINE_DIR)
    add_subdirectory("${GAME_ENGINE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/engine" EXCLUDE_FROM_ALL)
endif()


set(HOLLOWKIN_CORE_SOURCES
    src/hollowkin/data.cpp
    src/hollowkin/rules.cpp
    src/hollowkin/rng.cpp
    src/hollowkin/objects.cpp
    src/hollowkin/world.cpp
    src/hollowkin/world_turn.cpp
    src/hollowkin/world_log.cpp
    src/hollowkin/world_input.cpp
    src/hollowkin/hud.cpp
    src/hollowkin/sprites.cpp
    src/hollowkin/options.cpp
)
add_library(hollowkin_core STATIC ${HOLLOWKIN_CORE_SOURCES})
target_include_directories(hollowkin_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(hollowkin_core PUBLIC engine::engine)
target_compile_options(hollowkin_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

set(HOLLOWKIN_APP_SOURCES
    src/hollowkin/app/hollowkin_app.cpp
    src/hollowkin/app/hollowkin_render.cpp
)
list(TRANSFORM HOLLOWKIN_APP_SOURCES PREPEND "${PROJECT_SOURCE_DIR}/")
set(HOLLOWKIN_APP_DEFINITIONS GAME_FONT_PATH="${GAME_HUD_FONT}")
list(APPEND HOLLOWKIN_APP_DEFINITIONS HOLLOWKIN_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/hollowkin/")
add_executable(hollowkin src/hollowkin/app/main.cpp ${HOLLOWKIN_APP_SOURCES})
target_link_libraries(hollowkin PRIVATE hollowkin_core)
target_compile_definitions(hollowkin PRIVATE ${HOLLOWKIN_APP_DEFINITIONS})
target_compile_options(hollowkin PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

option(GAME_BUILD_TESTS "Build game regression checks" ON)
if(GAME_BUILD_TESTS)
    enable_testing()
    add_test(NAME build_setup COMMAND "${CMAKE_COMMAND}"
        "-DGAME_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/setup-checks"
        "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_setup_tests.cmake")
    add_subdirectory(tests)
endif()
