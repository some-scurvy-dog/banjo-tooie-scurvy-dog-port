# Existing settings/profile regressions, independent of the retired product host. Included by CMakeLists.txt only
# under BUILD_TESTING.
add_executable(frontend_config_migration_test
    tests/frontend_config_migration_test.cpp src/main/frontend_config.cpp)
target_include_directories(frontend_config_migration_test PRIVATE
    src/main "${_baseline_rt64}/src/contrib")
target_compile_options(frontend_config_migration_test PRIVATE -UNDEBUG)
add_test(NAME frontend_config_migration COMMAND frontend_config_migration_test)

add_executable(frontend_input_test
    tests/frontend_input_test.cpp src/main/frontend_input_preference.cpp)
# SDL's dummy driver grants no keyboard focus: test-target-only focus admission, as baseline_input_host_test.
_baseline_force_include(frontend_input_test "${CMAKE_SOURCE_DIR}/tests/baseline_input_focus.h")
target_include_directories(frontend_input_test PRIVATE
    src/main src/game "${RUNTIME_RECOMP_INCLUDE}"
    $<TARGET_PROPERTY:ultramodern,INTERFACE_INCLUDE_DIRECTORIES>
    $<TARGET_PROPERTY:librecomp,INTERFACE_INCLUDE_DIRECTORIES>
    "${_baseline_rt64}/src/contrib" ${SDL2_INCLUDE_DIRS})
target_compile_definitions(frontend_input_test PRIVATE TOOIE_NATIVE_HOST=1 SDL_MAIN_HANDLED)
target_compile_options(frontend_input_test PRIVATE -UNDEBUG)
target_link_libraries(frontend_input_test PRIVATE ${_baseline_sdl_link})
if(WIN32)
    add_custom_command(TARGET frontend_input_test POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${_baseline_sdl}/lib/x64/SDL2.dll" "$<TARGET_FILE_DIR:frontend_input_test>/SDL2.dll")
endif()
add_test(NAME frontend_input COMMAND frontend_input_test)
set_tests_properties(frontend_input PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")

# Real widgets with an in-memory ImGui context: no game, GPU or personal profile.
foreach(_ui_test IN ITEMS ui_menu launcher_menu details_overlay)
    if(_ui_test STREQUAL "ui_menu")
        set(_ui_source src/main/settings_menu.cpp)
    elseif(_ui_test STREQUAL "launcher_menu")
        set(_ui_source src/main/launcher_menu.cpp)
    else()
        set(_ui_source src/main/details_overlay.cpp src/main/details_sample.cpp)
    endif()
    add_executable(${_ui_test}_test tests/${_ui_test}_test.cpp ${_ui_source}
        "${_baseline_rt64}/src/contrib/imgui/imgui.cpp"
        "${_baseline_rt64}/src/contrib/imgui/imgui_draw.cpp"
        "${_baseline_rt64}/src/contrib/imgui/imgui_tables.cpp"
        "${_baseline_rt64}/src/contrib/imgui/imgui_widgets.cpp")
    target_include_directories(${_ui_test}_test PRIVATE src src/main
        "${_baseline_rt64}/src/contrib" ${SDL2_INCLUDE_DIRS}
        "${RUNTIME_RECOMP_INCLUDE}" "${RUNTIME_ROOT}/ultramodern/include")
    target_compile_definitions(${_ui_test}_test PRIVATE BASELINE_PLAYER=1 SDL_MAIN_HANDLED NOMINMAX)
    target_compile_definitions(${_ui_test}_test PRIVATE BASELINE_FIRST_PERSON_AIM=1 BASELINE_TROT_TOGGLE=1 BASELINE_QUIET_TROT=1
        "TOOIE_UI_FONT_PATH=\"${CMAKE_SOURCE_DIR}/assets/InterVariable.ttf\"")
    target_compile_options(${_ui_test}_test PRIVATE -UNDEBUG)
    add_test(NAME ${_ui_test} COMMAND ${_ui_test}_test)
endforeach()

# Developer-only screenshots of the actual widgets, without a game or window.
add_executable(ui_preview tools/dev/ui_preview.cpp src/main/settings_menu.cpp
    src/main/launcher_menu.cpp src/main/details_overlay.cpp src/main/details_sample.cpp
    "${_baseline_rt64}/src/contrib/imgui/imgui.cpp"
    "${_baseline_rt64}/src/contrib/imgui/imgui_draw.cpp"
    "${_baseline_rt64}/src/contrib/imgui/imgui_tables.cpp"
    "${_baseline_rt64}/src/contrib/imgui/imgui_widgets.cpp")
target_include_directories(ui_preview PRIVATE src src/main "${_baseline_rt64}/src/contrib"
    ${SDL2_INCLUDE_DIRS} "${RUNTIME_RECOMP_INCLUDE}" "${RUNTIME_ROOT}/ultramodern/include")
target_compile_definitions(ui_preview PRIVATE BASELINE_PLAYER=1 BASELINE_FIRST_PERSON_AIM=1
    BASELINE_TROT_TOGGLE=1 BASELINE_QUIET_TROT=1 SDL_MAIN_HANDLED NOMINMAX)

add_executable(details_sample_test tests/details_sample_test.cpp src/main/details_sample.cpp
    src/game/details_imports.cpp)
target_include_directories(details_sample_test PRIVATE src "${RUNTIME_RECOMP_INCLUDE}")
target_compile_options(details_sample_test PRIVATE -UNDEBUG)
add_test(NAME details_sample COMMAND details_sample_test)

add_executable(input_steps_test tests/input_steps_test.cpp)
target_include_directories(input_steps_test PRIVATE src/main)
add_test(NAME input_steps COMMAND input_steps_test)
add_executable(game_moves_test tests/game_moves_test.cpp)
target_include_directories(game_moves_test PRIVATE src/main)
target_compile_options(game_moves_test PRIVATE -UNDEBUG)
add_test(NAME game_moves COMMAND game_moves_test)

add_executable(egg_sample_test tests/egg_sample_test.cpp)
target_compile_options(egg_sample_test PRIVATE -UNDEBUG)
add_test(NAME egg_sample COMMAND egg_sample_test)
add_test(NAME check_opening COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/check_opening_test.py")

add_executable(camera_sample_test tests/camera_sample_test.cpp)
target_include_directories(camera_sample_test PRIVATE include)
target_compile_options(camera_sample_test PRIVATE -UNDEBUG)
add_test(NAME camera_sample COMMAND camera_sample_test)

add_executable(ordinary_stick_test tests/ordinary_stick_test.cpp)
target_compile_options(ordinary_stick_test PRIVATE -UNDEBUG)
add_test(NAME ordinary_stick COMMAND ordinary_stick_test)
add_test(NAME game_test_runner COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tests/game_test_runner_test.py")
