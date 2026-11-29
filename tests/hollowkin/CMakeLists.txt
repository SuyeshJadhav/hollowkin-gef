function(add_hollowkin_test name)
    if(ARGC GREATER 1)
        add_test(NAME hollowkin_${name} ${ARGN})
        return()
    endif()
    set(source "${name}_tests.cpp")
    if(name STREQUAL "build_mode")
        set(source "${PROJECT_SOURCE_DIR}/tests/build_mode_tests.cpp")
    endif()
    add_executable(hollowkin_${name}_tests "${source}")
    target_link_libraries(hollowkin_${name}_tests PRIVATE hollowkin_core)
    target_include_directories(hollowkin_${name}_tests PRIVATE "${PROJECT_SOURCE_DIR}/tests")
    if(MSVC)
        target_compile_options(hollowkin_${name}_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(hollowkin_${name}_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME hollowkin_${name} COMMAND hollowkin_${name}_tests)
    set_tests_properties(hollowkin_${name} PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
endfunction()

add_hollowkin_test(build_mode)
add_hollowkin_test(chart)
add_hollowkin_test(damage)
add_hollowkin_test(rng)
add_hollowkin_test(order)
add_hollowkin_test(ai)
add_hollowkin_test(end_turn)
add_hollowkin_test(pools)
add_hollowkin_test(turn)
add_hollowkin_test(faint)
add_hollowkin_test(log)
add_hollowkin_test(keyboard)
add_hollowkin_test(hud)
add_hollowkin_test(sprites)
target_compile_definitions(hollowkin_sprites_tests PRIVATE
    HOLLOWKIN_ASSET_DIR="${PROJECT_SOURCE_DIR}/assets/hollowkin")
add_hollowkin_test(background_assets)
target_compile_definitions(hollowkin_background_assets_tests PRIVATE
    HOLLOWKIN_ASSET_DIR="${PROJECT_SOURCE_DIR}/assets/hollowkin")
add_hollowkin_test(options)
add_hollowkin_test(help COMMAND "${CMAKE_COMMAND}"
    "-DHOLLOWKIN_EXECUTABLE=$<TARGET_FILE:hollowkin>"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/help_test.cmake")
add_hollowkin_test(bad_option COMMAND hollowkin --bogus)
set_tests_properties(hollowkin_bad_option PROPERTIES WILL_FAIL TRUE)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_FOUND AND CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    add_executable(hollowkin_smoke_probe hollowkin_smoke.cpp
        "${PROJECT_SOURCE_DIR}/src/hollowkin/app/main.cpp" ${HOLLOWKIN_APP_SOURCES})
    target_link_libraries(hollowkin_smoke_probe PRIVATE hollowkin_core SDL3::SDL3)
    target_compile_definitions(hollowkin_smoke_probe PRIVATE main=game_main
        ${HOLLOWKIN_APP_DEFINITIONS})
    target_link_options(hollowkin_smoke_probe PRIVATE "-Wl,--wrap=SDL_GetKeyboardState")
    add_hollowkin_test(app_smoke COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/hollowkin_smoke.py" --probe "$<TARGET_FILE:hollowkin_smoke_probe>")
    set_tests_properties(hollowkin_app_smoke PROPERTIES TIMEOUT 150 RUN_SERIAL TRUE LABELS app)
endif()

add_hollowkin_test(transcript)

if(Python3_FOUND)
    add_hollowkin_test(diff_report COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/diff_report_test.py"
        "${PROJECT_SOURCE_DIR}/tools/diff_report.py")
endif()

add_hollowkin_test(layout)
target_compile_definitions(hollowkin_layout_tests PRIVATE
    HOLLOWKIN_ASSET_DIR="${PROJECT_SOURCE_DIR}/assets/hollowkin")

add_hollowkin_test(ui_assets)
target_compile_definitions(hollowkin_ui_assets_tests PRIVATE
    HOLLOWKIN_ASSET_DIR="${PROJECT_SOURCE_DIR}/assets/hollowkin")

add_hollowkin_test(ui_hud)
