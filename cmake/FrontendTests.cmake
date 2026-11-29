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
