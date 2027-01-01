# Supported regression tests (opt-in: BUILD_TESTING, the windows-tests/linux-tests presets). CMakeLists.txt includes
# this file after cmake/Baseline.cmake only when testing is enabled, so the ordinary player graph has no test target,
# test fixture generation or test registration. Every test uses the player's own selected sources, runtime children
# (prepared once by Baseline.cmake for the player) and variables. Test executables build with the ordinary build of
# this configuration.
if(_baseline_elf)
    add_executable(BaselinePlayerStartupTest tests/baseline_player_startup_posix_test.cpp
        ${_baseline_player_startup})
    target_link_libraries(BaselinePlayerStartupTest PRIVATE ${_baseline_sdl_link} nfd)
else()
    add_executable(BaselinePlayerStartupTest tests/baseline_player_startup_test.cpp
        ${_baseline_player_startup})
endif()
target_include_directories(BaselinePlayerStartupTest PRIVATE "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game" "${_player_generated}")
target_include_directories(BaselinePlayerStartupTest PRIVATE "${_baseline_rt64}/src/contrib")
target_compile_definitions(BaselinePlayerStartupTest PRIVATE NOMINMAX)
if(NOT _baseline_elf)
    target_link_libraries(BaselinePlayerStartupTest PRIVATE ${_baseline_startup_libraries})
endif()
set_target_properties(BaselinePlayerStartupTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
# Synthetic SI observation contract of the maintained provider above. The test stubs every ultramodern service that
# si_adapter.cpp calls, so it links no runtime. It is not a live guest challenge.
add_executable(baseline_si_observation_test tests/si_observation_test.cpp src/main/si_adapter.cpp)
target_include_directories(baseline_si_observation_test PRIVATE "${CMAKE_SOURCE_DIR}/src/main" "${RUNTIME_RECOMP_INCLUDE}"
    "${RUNTIME_ROOT}/ultramodern/include" "${RUNTIME_ROOT}/thirdparty/concurrentqueue" "${RUNTIME_ROOT}/thirdparty")
target_compile_features(baseline_si_observation_test PRIVATE cxx_std_20)
target_compile_definitions(baseline_si_observation_test PRIVATE NOMINMAX)
if(MSVC OR "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}" STREQUAL "MSVC")
    # The test catches exceptions thrown through the extern-C provider; these override any inherited /EHsc.
    target_compile_options(baseline_si_observation_test PRIVATE /EHs /EHc-)
endif()
add_test(NAME baseline_si_observation COMMAND baseline_si_observation_test)
# IPL3 scatter contract against the protected original ROM: registered only when this build's cache names a local
# copy. The path stays in the local build cache and is never shipped.
set(TOOIE_BASELINE_LOCAL_ROM "" CACHE FILEPATH "Local original ROM for baseline_ipl3_boot_state (local-only, protected)")
if(TOOIE_BASELINE_LOCAL_ROM)
    # The test's IPL3 offsets/digest header is generated from that same local ROM by an ordinary build edge.
    set(_baseline_ipl3_dir "${CMAKE_BINARY_DIR}/baseline/ipl3-scatter")
    add_custom_command(OUTPUT "${_baseline_ipl3_dir}/ipl3_shape.hpp"
        COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_SOURCE_DIR}/tools/prepare_ipl3_shape.py"
            --rom "${TOOIE_BASELINE_LOCAL_ROM}" --output "${_baseline_ipl3_dir}/ipl3_shape.hpp"
        DEPENDS "${TOOIE_BASELINE_LOCAL_ROM}" "${CMAKE_SOURCE_DIR}/tools/prepare_ipl3_shape.py"
        COMMENT "IPL3 shape header from the local ROM (baseline_ipl3_boot_state)" VERBATIM)
    add_executable(baseline_ipl3_boot_state_test tests/ipl3_boot_state_test.cpp
        src/game/ipl3_boot_state.cpp src/main/platform_support.cpp "${_baseline_ipl3_dir}/ipl3_shape.hpp")
    target_include_directories(baseline_ipl3_boot_state_test PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main"
        "${CMAKE_SOURCE_DIR}/src/game" "${_baseline_ipl3_dir}")
    target_compile_features(baseline_ipl3_boot_state_test PRIVATE cxx_std_20)
    target_link_libraries(baseline_ipl3_boot_state_test PRIVATE ${_baseline_platform_libraries})
    add_test(NAME baseline_ipl3_boot_state COMMAND baseline_ipl3_boot_state_test "${TOOIE_BASELINE_LOCAL_ROM}")
endif()
add_executable(BaselineSavePublicationTest tests/baseline_save_publication_test.cpp src/main/runtime_save_root.cpp)
target_include_directories(BaselineSavePublicationTest PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
foreach(_mode IN ITEMS main-absent malformed-main both-valid temporary-incomplete backup-refused promotion-refused)
add_test(NAME baseline_save_publication_${_mode} COMMAND BaselineSavePublicationTest ${_mode}
    "${CMAKE_BINARY_DIR}/baseline/save-publication")
set_tests_properties(baseline_save_publication_${_mode} PROPERTIES TIMEOUT 15)
endforeach()
# The prepared runtime sources the player compiles (tools/bootstrap_dependencies.py, dependency-patches/runtime).
set(_tests_runtime_events "${RUNTIME_ROOT}/ultramodern/src/events.cpp")
set(_tests_runtime_recomp "${RUNTIME_ROOT}/librecomp/src/recomp.cpp")
set(_tests_runtime_patches "${CMAKE_SOURCE_DIR}/dependency-patches/runtime")
set(_tests_parent_tool "${CMAKE_SOURCE_DIR}/tests/prepare_runtime_parent.py")
# The overlay dispatcher on the selected runtime's real mapping operation (the patched overlays.cpp):
# supported cases, the adjoining-section unload, and four refusals that must stop with their message.
add_executable(baseline_overlay_dispatch_test tests/overlay_dispatch_test.cpp
    src/game/overlay_dispatch.cpp "${RUNTIME_ROOT}/librecomp/src/overlays.cpp")
target_include_directories(baseline_overlay_dispatch_test PRIVATE $<TARGET_PROPERTY:librecomp,INCLUDE_DIRECTORIES>
    "${RUNTIME_RECOMP_INCLUDE}" "${RUNTIME_ROOT}/librecomp/include" "${RUNTIME_ROOT}/librecomp/include/librecomp")
target_compile_definitions(baseline_overlay_dispatch_test PRIVATE $<TARGET_PROPERTY:librecomp,COMPILE_DEFINITIONS>)
target_compile_features(baseline_overlay_dispatch_test PRIVATE cxx_std_20)
target_link_libraries(baseline_overlay_dispatch_test PRIVATE Threads::Threads)
add_test(NAME baseline_overlay_dispatch COMMAND baseline_overlay_dispatch_test)
set_tests_properties(baseline_overlay_dispatch PROPERTIES TIMEOUT 15)
add_test(NAME baseline_overlay_dispatch_reset-executing COMMAND baseline_overlay_dispatch_test reset-executing)
set_tests_properties(baseline_overlay_dispatch_reset-executing PROPERTIES
    PASS_REGULAR_EXPRESSION "overlay metadata reset while its function is still executing" TIMEOUT 10)
foreach(_case IN ITEMS unknown-thunk unload-executing prefree-other-image move-other-image)
    add_test(NAME baseline_overlay_dispatch_${_case} COMMAND baseline_overlay_dispatch_test ${_case})
endforeach()
set_tests_properties(baseline_overlay_dispatch_unknown-thunk PROPERTIES
    PASS_REGULAR_EXPRESSION "neither the table jump nor the alternate call")
set_tests_properties(baseline_overlay_dispatch_unload-executing PROPERTIES
    PASS_REGULAR_EXPRESSION "while its function is still executing")
set_tests_properties(baseline_overlay_dispatch_prefree-other-image baseline_overlay_dispatch_move-other-image
    PROPERTIES PASS_REGULAR_EXPRESSION "mapped at another address")
add_executable(BaselineDPFreezeRegression tests/baseline_dp_freeze_test.cpp "${RUNTIME_ROOT}/librecomp/src/dp.cpp")
target_include_directories(BaselineDPFreezeRegression PRIVATE "${RUNTIME_RECOMP_INCLUDE}" "${RUNTIME_ROOT}/ultramodern/include")
target_link_libraries(BaselineDPFreezeRegression PRIVATE Threads::Threads)
add_test(NAME baseline_dp_freeze COMMAND BaselineDPFreezeRegression)
set_tests_properties(baseline_dp_freeze PROPERTIES TIMEOUT 15)
if(WIN32)
    # Exercise the selected Plume loop and RT64 error propagation without a window or a GPU.
    set(_graphics_fixture "${CMAKE_BINARY_DIR}/baseline/test-fixtures/graphics")
    function(_graphics_test_section source first last output)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
        file(READ "${source}" contents)
        string(FIND "${contents}" "${first}" start)
        string(FIND "${contents}" "${first}" start_last REVERSE)
        string(FIND "${contents}" "${last}" end)
        string(FIND "${contents}" "${last}" end_last REVERSE)
        if(start LESS 0 OR end LESS_EQUAL start OR NOT start EQUAL start_last OR NOT end EQUAL end_last)
            message(FATAL_ERROR "Could not identify the graphics startup code in ${source}")
        endif()
        math(EXPR count "${end} - ${start}")
        string(SUBSTRING "${contents}" ${start} ${count} section)
        file(CONFIGURE OUTPUT "${_graphics_fixture}/${output}" CONTENT "@section@" @ONLY)
    endfunction()
    _graphics_test_section("${_baseline_rt64}/src/contrib/plume/plume_d3d12.cpp"
        "// Detect adapter to use that will offer" "#ifdef D3D12_DEBUG_SET_STABLE_POWER_STATE" adapter.inc)
    _graphics_test_section("${_baseline_rt64}/src/hle/rt64_application.cpp"
        "#   ifdef _WIN64\n        if (!DynamicLibraries::load())" "// Attempt to load the configuration." libraries.inc)
    add_executable(graphics_startup_test tests/graphics_startup_test.cpp)
    target_include_directories(graphics_startup_test PRIVATE "${_graphics_fixture}" "${_baseline_rt64}/src"
        "${_baseline_rt64}/src/contrib")
    target_compile_definitions(graphics_startup_test PRIVATE NOMINMAX)
    target_compile_features(graphics_startup_test PRIVATE cxx_std_20)
    add_test(NAME graphics_startup COMMAND graphics_startup_test)
endif()
set(_sp_fixture "${CMAKE_BINARY_DIR}/baseline/test-fixtures/sp-task")
# Negative-control parent: the player's events.cpp with the events-sp-exception repair reversed.
add_custom_command(OUTPUT "${_sp_fixture}/events_parent.cpp"
    COMMAND "${Python3_EXECUTABLE}" -B "${_tests_parent_tool}" "${_tests_runtime_events}"
        "${_tests_runtime_patches}/events-sp-exception.patch" "${_sp_fixture}/events_parent.cpp"
    DEPENDS "${_tests_runtime_events}" "${_tests_runtime_patches}/events-sp-exception.patch" "${_tests_parent_tool}" VERBATIM)
foreach(_mode IN ITEMS selected parent)
    if(_mode STREQUAL "selected")
        set(_sp_source "${_tests_runtime_events}")
        set(_sp_mode player)
    else()
        set(_sp_source "${_sp_fixture}/events_parent.cpp")
        set(_sp_mode parent)
    endif()
    add_custom_command(OUTPUT "${_sp_fixture}/sp_task_${_mode}.inc"
        BYPRODUCTS "${_sp_fixture}/sp_task_${_mode}.json"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/prepare_sp_task_fixture.py"
            "${_sp_mode}" "${_sp_source}" "${_sp_fixture}/sp_task_${_mode}.inc"
        DEPENDS "${_sp_source}" "${CMAKE_SOURCE_DIR}/tests/prepare_sp_task_fixture.py" VERBATIM)
endforeach()
add_executable(BaselineSPTaskTest tests/baseline_sp_task_test.cpp "${_sp_fixture}/sp_task_selected.inc")
add_executable(BaselineSPTaskParentTest tests/baseline_sp_task_test.cpp "${_sp_fixture}/sp_task_parent.inc")
target_compile_definitions(BaselineSPTaskParentTest PRIVATE SP_TASK_PARENT=1)
foreach(_target IN ITEMS BaselineSPTaskTest BaselineSPTaskParentTest)
    target_include_directories(${_target} PRIVATE "${_sp_fixture}")
    target_compile_features(${_target} PRIVATE cxx_std_17)
    target_link_libraries(${_target} PRIVATE Threads::Threads)
endforeach()
foreach(_mode IN ITEMS success runtime-error bad-alloc unsupported)
    add_test(NAME baseline_sp_task_${_mode} COMMAND BaselineSPTaskTest "${_mode}")
    set_tests_properties(baseline_sp_task_${_mode} PROPERTIES TIMEOUT 10)
endforeach()
add_test(NAME baseline_sp_task_parent_negative COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_SOURCE_DIR}/tests/prepare_sp_task_fixture.py" --check-negative "$<TARGET_FILE:BaselineSPTaskParentTest>")
set_tests_properties(baseline_sp_task_parent_negative PROPERTIES TIMEOUT 10)
# Actual startup-thread routing and unstarted-VI join over the player's runtime sources; each parent is that source with
# one repair reversed (recomp-terminal-fence, events-startup-join).
set(_st_fixture "${CMAKE_BINARY_DIR}/baseline/test-fixtures/startup-terminal")
set(_st_tool "${CMAKE_SOURCE_DIR}/tests/prepare_startup_terminal_fixture.py")
foreach(_st_parent_row IN ITEMS "recomp|${_tests_runtime_recomp}|recomp-terminal-fence"
        "events|${_tests_runtime_events}|events-startup-join")
    string(REPLACE "|" ";" _st_parent_row "${_st_parent_row}")
    list(GET _st_parent_row 0 _st_kind)
    list(GET _st_parent_row 1 _st_runtime_source)
    list(GET _st_parent_row 2 _st_patch)
    add_custom_command(OUTPUT "${_st_fixture}/${_st_kind}_parent.cpp"
        COMMAND "${Python3_EXECUTABLE}" -B "${_tests_parent_tool}" "${_st_runtime_source}"
            "${_tests_runtime_patches}/${_st_patch}.patch" "${_st_fixture}/${_st_kind}_parent.cpp"
        DEPENDS "${_st_runtime_source}" "${_tests_runtime_patches}/${_st_patch}.patch" "${_tests_parent_tool}" VERBATIM)
endforeach()
set(_st_sources recomp-selected "${_tests_runtime_recomp}" startup_game_thread_selected
    recomp-parent "${_st_fixture}/recomp_parent.cpp" startup_game_thread_parent
    events-player "${_tests_runtime_events}" startup_join_events_selected
    events-parent "${_st_fixture}/events_parent.cpp" startup_join_events_parent)
while(_st_sources)
    list(POP_FRONT _st_sources _st_mode _st_source _st_name)
    add_custom_command(OUTPUT "${_st_fixture}/${_st_name}.inc"
        BYPRODUCTS "${_st_fixture}/${_st_name}.json"
        COMMAND "${Python3_EXECUTABLE}" "${_st_tool}" "${_st_mode}" "${_st_source}" "${_st_fixture}/${_st_name}.inc"
        DEPENDS "${_st_source}" "${_st_tool}" VERBATIM)
endwhile()
add_executable(BaselineStartupTerminalTest tests/baseline_startup_terminal_test.cpp
    "${_st_fixture}/startup_game_thread_selected.inc" "${_st_fixture}/startup_join_events_selected.inc")
add_executable(BaselineStartupRecompParentTest tests/baseline_startup_terminal_test.cpp
    "${_st_fixture}/startup_game_thread_parent.inc" "${_st_fixture}/startup_join_events_selected.inc")
target_compile_definitions(BaselineStartupRecompParentTest PRIVATE STARTUP_RECOMP_PARENT=1)
add_executable(BaselineStartupEventsParentTest tests/baseline_startup_terminal_test.cpp
    "${_st_fixture}/startup_game_thread_selected.inc" "${_st_fixture}/startup_join_events_parent.inc")
target_compile_definitions(BaselineStartupEventsParentTest PRIVATE STARTUP_EVENTS_PARENT=1)
foreach(_target IN ITEMS BaselineStartupTerminalTest BaselineStartupRecompParentTest BaselineStartupEventsParentTest)
    target_include_directories(${_target} PRIVATE "${_st_fixture}")
    target_compile_features(${_target} PRIVATE cxx_std_20)
    target_link_libraries(${_target} PRIVATE Threads::Threads)
endforeach()
foreach(_mode IN ITEMS recomp-normal recomp-renderer-throw recomp-boot-throw recomp-terminated
        recomp-mod-error-quit-race recomp-quit-before-start events-unstarted-vi events-started-vi)
    add_test(NAME baseline_startup_terminal_${_mode} COMMAND BaselineStartupTerminalTest "${_mode}")
    set_tests_properties(baseline_startup_terminal_${_mode} PROPERTIES TIMEOUT 10)
endforeach()
foreach(_kind IN ITEMS recomp events)
    if(_kind STREQUAL "recomp")
        set(_st_parent BaselineStartupRecompParentTest)
    else()
        set(_st_parent BaselineStartupEventsParentTest)
    endif()
    add_test(NAME baseline_startup_terminal_${_kind}_parent_negative COMMAND "${Python3_EXECUTABLE}" "${_st_tool}"
        --check-negative ${_kind} "$<TARGET_FILE:${_st_parent}>")
    set_tests_properties(baseline_startup_terminal_${_kind}_parent_negative PROPERTIES TIMEOUT 10)
endforeach()
# Use the player's audio adapter and the stock runtime's task copy/DMA. Only the
# translated instruction providers are replaced, so the test can observe the exact
# DMEM input and exercise both overlay selections and unsupported exits.
add_executable(baseline_audio_rsp_test tests/audio_rsp_public_test.cpp
    src/game/tooie_audio_rsp.cpp src/main/platform_support.cpp)
target_include_directories(baseline_audio_rsp_test PRIVATE src/game src/main generated/audio_mission01)
target_link_libraries(baseline_audio_rsp_test PRIVATE librecomp Threads::Threads ${_baseline_platform_libraries})
add_test(NAME baseline_audio_rsp COMMAND baseline_audio_rsp_test "${TOOIE_GUEST_ROM}")
set_tests_properties(baseline_audio_rsp PROPERTIES TIMEOUT 20)

add_executable(platform_support_test tests/platform_support_test.cpp src/main/platform_support.cpp)
target_include_directories(platform_support_test PRIVATE src src/main src/game)
target_link_libraries(platform_support_test PRIVATE ${_baseline_platform_libraries})
set_target_properties(platform_support_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_test(NAME platform_support COMMAND platform_support_test "${CMAKE_BINARY_DIR}/baseline/platform-support-test")
if(_baseline_elf)
    # mkdtemp under the system temp folder; drvfs rejects required no-replace rename.
    add_test(NAME baseline_player_startup COMMAND BaselinePlayerStartupTest)
else()
    add_test(NAME baseline_player_startup COMMAND BaselinePlayerStartupTest "${CMAKE_BINARY_DIR}/baseline/player-test")
endif()
set_tests_properties(baseline_player_startup PROPERTIES TIMEOUT 30)
add_executable(baseline_input_host_test
    tests/baseline_input_host_test.cpp src/main/minimum_host.cpp src/main/details_sample.cpp
    src/main/issue_evidence.cpp src/main/platform_support.cpp
    src/main/frontend_input_preference.cpp src/main/frontend_config.cpp src/game/widescreen.cpp src/main/virtual_clock.cpp)
target_compile_definitions(baseline_input_host_test PRIVATE BASELINE_PLAYER=1 SDL_MAIN_HANDLED NOMINMAX)
target_compile_options(baseline_input_host_test PRIVATE -UNDEBUG)
_baseline_force_include(baseline_input_host_test "${CMAKE_SOURCE_DIR}/tests/baseline_input_focus.h")
target_include_directories(baseline_input_host_test PRIVATE
    "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game" "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game"
    "${_baseline_rt64}/src/contrib" "${_player_generated}" "${SDL2_INCLUDE_DIRS}"
    "${RUNTIME_RECOMP_INCLUDE}" "${RUNTIME_ROOT}/ultramodern/include")
target_link_libraries(baseline_input_host_test PRIVATE
    ${_baseline_sdl_link} ${_baseline_startup_libraries} ${_baseline_platform_libraries})
set_target_properties(baseline_input_host_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_dependencies(baseline_input_host_test TooieControllerDatabase)
if(NOT _baseline_elf)
    add_custom_command(TARGET baseline_input_host_test POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_sdl}/lib/x64/SDL2.dll"
            "$<TARGET_FILE_DIR:baseline_input_host_test>" VERBATIM)
endif()
add_test(NAME baseline_input_host COMMAND baseline_input_host_test)
set_tests_properties(baseline_input_host PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy" TIMEOUT 30)
add_executable(baseline_output_rate_test tests/baseline_output_rate_test.cpp
    src/game/presentation_config.cpp src/game/widescreen.cpp
    src/main/issue_evidence.cpp src/main/platform_support.cpp)
target_link_libraries(baseline_output_rate_test PRIVATE ${_baseline_platform_libraries})
target_link_libraries(baseline_output_rate_test PRIVATE rt64)
if(NOT _baseline_elf)
    target_link_directories(baseline_output_rate_test PRIVATE "${_baseline_sdl}/lib/x64")
endif()
target_compile_definitions(baseline_output_rate_test PRIVATE BASELINE_PLAYER=1 NOMINMAX HLSL_CPU SDL_MAIN_HANDLED)
target_compile_options(baseline_output_rate_test PRIVATE -UNDEBUG)
target_include_directories(baseline_output_rate_test PRIVATE src src/main src/game
    "${CMAKE_SOURCE_DIR}/patches/minimum-host"
    "${RUNTIME_ROOT}/ultramodern/include" "${RUNTIME_RECOMP_INCLUDE}"
    "${_baseline_rt64}/src" "${_baseline_rt64}/src/contrib"
    "${RUNTIME_ROOT}/thirdparty"
    "${_baseline_rt64}/src/contrib/hlslpp/include" "${_baseline_rt64}/src/contrib/plume"
    ${SDL2_INCLUDE_DIRS})
set_target_properties(baseline_output_rate_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_test(NAME baseline_output_rate COMMAND baseline_output_rate_test)
add_executable(baseline_issue_evidence_test tests/baseline_issue_evidence_test.cpp
    src/main/platform_support.cpp)
target_compile_definitions(baseline_issue_evidence_test PRIVATE BASELINE_PLAYER=1 NOMINMAX)
target_compile_options(baseline_issue_evidence_test PRIVATE -UNDEBUG)
target_include_directories(baseline_issue_evidence_test PRIVATE src src/main src/game "${_baseline_rt64}/src/contrib")
target_link_libraries(baseline_issue_evidence_test PRIVATE Threads::Threads ${_baseline_platform_libraries})
set_target_properties(baseline_issue_evidence_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/baseline/issue-evidence-test")
add_test(NAME baseline_issue_evidence COMMAND baseline_issue_evidence_test "${CMAKE_BINARY_DIR}/baseline/issue-evidence-test")
set_tests_properties(baseline_issue_evidence PROPERTIES TIMEOUT 30)
add_executable(baseline_texture_pack_notice_test tests/baseline_texture_pack_notice_test.cpp)
target_compile_options(baseline_texture_pack_notice_test PRIVATE -UNDEBUG)
set_target_properties(baseline_texture_pack_notice_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_test(NAME baseline_texture_pack_notice COMMAND baseline_texture_pack_notice_test)
# Header-only use of Runtime's public config types: the player's own librecomp include set, nothing linked.
get_target_property(_baseline_librecomp_includes librecomp INCLUDE_DIRECTORIES)
add_executable(baseline_texture_pack_option_test tests/baseline_texture_pack_option_test.cpp)
target_compile_definitions(baseline_texture_pack_option_test PRIVATE NOMINMAX)
target_compile_options(baseline_texture_pack_option_test PRIVATE -UNDEBUG)
target_include_directories(baseline_texture_pack_option_test PRIVATE ${_baseline_librecomp_includes}
    "${RUNTIME_RECOMP_INCLUDE}")
set_target_properties(baseline_texture_pack_option_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_test(NAME baseline_texture_pack_option COMMAND baseline_texture_pack_option_test)
add_executable(baseline_issue_evidence_guest_test tests/baseline_issue_evidence_guest_test.cpp)
target_compile_definitions(baseline_issue_evidence_guest_test PRIVATE NOMINMAX)
target_include_directories(baseline_issue_evidence_guest_test PRIVATE src/main src/game "${RUNTIME_RECOMP_INCLUDE}")
set_target_properties(baseline_issue_evidence_guest_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_test(NAME baseline_issue_evidence_guest COMMAND baseline_issue_evidence_guest_test)
# Visible-branch continuity (bk_pipeline.h): selector choice, appearance rows, body latch, direct commit.
add_executable(baseline_bk_branch_history_test tests/baseline_bk_branch_history_test.cpp)
target_compile_definitions(baseline_bk_branch_history_test PRIVATE NOMINMAX)
target_compile_options(baseline_bk_branch_history_test PRIVATE -UNDEBUG)
target_include_directories(baseline_bk_branch_history_test PRIVATE src/main src/game)
set_target_properties(baseline_bk_branch_history_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
add_test(NAME baseline_bk_branch_history COMMAND baseline_bk_branch_history_test)

# Reuse the maintained S20 fixture against this baseline's actual RT64 archive.
add_executable(baseline_rt64_owner_S_test tests/rt64_scene_match_policy_test.cpp)
target_link_libraries(baseline_rt64_owner_S_test PRIVATE rt64)
if(NOT _baseline_elf)
    target_link_directories(baseline_rt64_owner_S_test PRIVATE "${_baseline_sdl}/lib/x64")
endif()
target_compile_definitions(baseline_rt64_owner_S_test PRIVATE TOOIE_V10_ARM=0 HLSL_CPU)
target_compile_options(baseline_rt64_owner_S_test PRIVATE -UNDEBUG)
target_include_directories(baseline_rt64_owner_S_test PRIVATE src src/main src/game
    "${_baseline_rt64}/src" "${_baseline_rt64}/src/contrib"
    "${_baseline_rt64}/src/contrib/hlslpp/include" "${_baseline_rt64}/src/contrib/plume")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/baseline/rt64_generic")
set(_baseline_owner_map "${CMAKE_BINARY_DIR}/baseline/rt64_generic/S_RETAINED.map")
_baseline_link_map(baseline_rt64_owner_S_test "${_baseline_owner_map}")
add_test(NAME baseline_rt64_owner_S COMMAND baseline_rt64_owner_S_test)

# Same-scene projection eligibility regression against the sole selected archive.
add_executable(baseline_rt64_projection_match_test tests/rt64_projection_match_test.cpp)
target_link_libraries(baseline_rt64_projection_match_test PRIVATE rt64)
if(NOT _baseline_elf)
    target_link_directories(baseline_rt64_projection_match_test PRIVATE "${_baseline_sdl}/lib/x64")
endif()
target_compile_definitions(baseline_rt64_projection_match_test PRIVATE TOOIE_V10_ARM=0 HLSL_CPU)
target_compile_options(baseline_rt64_projection_match_test PRIVATE -UNDEBUG)
target_include_directories(baseline_rt64_projection_match_test PRIVATE "${CMAKE_SOURCE_DIR}" src
    "${_baseline_rt64}/src" "${_baseline_rt64}/src/contrib"
    "${_baseline_rt64}/src/contrib/hlslpp/include" "${_baseline_rt64}/src/contrib/plume")
set(_baseline_projection_map "${CMAKE_BINARY_DIR}/baseline/rt64_generic/PROJECTION_REUSE.map")
_baseline_link_map(baseline_rt64_projection_match_test "${_baseline_projection_map}")
add_test(NAME baseline_rt64_projection_match COMMAND baseline_rt64_projection_match_test)
# Both C++ fixtures run on ELF. The map reader requires MSVC decorated names and archive:member rows.
if(_baseline_elf)
    message(STATUS "GNU maps unsupported for baseline_rt64_owner_map and baseline_rt64_projection_match_map")
else()
    add_test(NAME baseline_rt64_owner_map COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tools/baseline/verify_rt64_generic_map.py" --map "${_baseline_owner_map}")
    add_test(NAME baseline_rt64_projection_match_map COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tools/baseline/verify_rt64_generic_map.py" --map "${_baseline_projection_map}")
endif()

# Preserve the combined projection supplied by the guest at frame endpoints.
add_executable(baseline_rt64_projection_preservation_test tests/rt64_projection_preservation_test.cpp)
target_link_libraries(baseline_rt64_projection_preservation_test PRIVATE rt64)
if(NOT _baseline_elf)
    target_link_directories(baseline_rt64_projection_preservation_test PRIVATE "${_baseline_sdl}/lib/x64")
endif()
target_compile_definitions(baseline_rt64_projection_preservation_test PRIVATE
    TOOIE_V10_ARM=0 HLSL_CPU TOOIE_RT64_PROJECTION_RESIDUAL_ONLY=1)
target_compile_options(baseline_rt64_projection_preservation_test PRIVATE -UNDEBUG)
target_include_directories(baseline_rt64_projection_preservation_test PRIVATE src src/main src/game
    "${_baseline_rt64}/src" "${_baseline_rt64}/src/contrib"
    "${_baseline_rt64}/src/contrib/hlslpp/include" "${_baseline_rt64}/src/contrib/plume")
add_test(NAME baseline_rt64_projection_preservation COMMAND baseline_rt64_projection_preservation_test)
if(NOT _baseline_elf)
    add_custom_command(TARGET baseline_rt64_projection_preservation_test POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_sdl}/lib/x64/SDL2.dll" "$<TARGET_FILE_DIR:baseline_rt64_projection_preservation_test>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_dxc}/dxcompiler.dll" "$<TARGET_FILE_DIR:baseline_rt64_projection_preservation_test>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_dxc}/dxil.dll" "$<TARGET_FILE_DIR:baseline_rt64_projection_preservation_test>"
        VERBATIM)
endif()

# The BK-style aspect contract (patches/camera/camera_aspect.h) against the host settings and RT64's AUTO rule.
add_executable(baseline_camera_aspect_test tests/camera_aspect_test.cpp src/game/widescreen.cpp)
target_include_directories(baseline_camera_aspect_test PRIVATE "${CMAKE_SOURCE_DIR}/src/game" "${CMAKE_SOURCE_DIR}/patches/camera"
    "${CMAKE_SOURCE_DIR}/patches/game" "${RUNTIME_RECOMP_INCLUDE}")
target_compile_features(baseline_camera_aspect_test PRIVATE cxx_std_20)
add_test(NAME baseline_camera_aspect COMMAND baseline_camera_aspect_test)
# Weather particle identity (patches/weather_identity.h): ID domain and the rule under the original vector operations.
add_executable(baseline_weather_identity_test tests/weather_identity_test.cpp)
target_include_directories(baseline_weather_identity_test PRIVATE "${CMAKE_SOURCE_DIR}/patches"
    "${CMAKE_SOURCE_DIR}/patches/silo" "${CMAKE_SOURCE_DIR}/patches/camera")
target_compile_features(baseline_weather_identity_test PRIVATE cxx_std_20)
add_test(NAME baseline_weather_identity COMMAND baseline_weather_identity_test)
# Core emitter particle identity (patches/particle_identity.h): ID domain and the stamping rule under the original
# emitter operations.
add_executable(baseline_particle_identity_test tests/particle_identity_test.cpp)
target_include_directories(baseline_particle_identity_test PRIVATE "${CMAKE_SOURCE_DIR}/patches"
    "${CMAKE_SOURCE_DIR}/patches/silo")
target_compile_features(baseline_particle_identity_test PRIVATE cxx_std_20)
add_test(NAME baseline_particle_identity COMMAND baseline_particle_identity_test)
# HUD and print-letter identity rules (patches/hud_identity.h).
add_executable(baseline_hud_identity_test tests/hud_identity_test.cpp)
target_include_directories(baseline_hud_identity_test PRIVATE "${CMAKE_SOURCE_DIR}/patches"
    "${CMAKE_SOURCE_DIR}/patches/silo" "${CMAKE_SOURCE_DIR}/patches/camera")
target_compile_features(baseline_hud_identity_test PRIVATE cxx_std_20)
add_test(NAME baseline_hud_identity COMMAND baseline_hud_identity_test)
# Letter quads (patches/silo/bk_text.inc): the production owner over a fake RDRAM window, print and kern letters.
add_executable(baseline_bk_text_test tests/bk_text_test.c)
target_include_directories(baseline_bk_text_test PRIVATE "${CMAKE_SOURCE_DIR}/patches/camera")
add_test(NAME baseline_bk_text COMMAND baseline_bk_text_test)
# Six-F4 BK float camera route and the E42F0 float ortho: camera_float.h against E443C's product and RT64's routing.
add_executable(baseline_camera_float_test tests/baseline_camera_float_test.cpp)
target_link_libraries(baseline_camera_float_test PRIVATE rt64)
if(NOT _baseline_elf)
    target_link_directories(baseline_camera_float_test PRIVATE "${_baseline_sdl}/lib/x64")
endif()
target_compile_definitions(baseline_camera_float_test PRIVATE HLSL_CPU)
target_compile_options(baseline_camera_float_test PRIVATE -UNDEBUG)
target_include_directories(baseline_camera_float_test PRIVATE
    "${CMAKE_SOURCE_DIR}/patches/camera"
    "${_baseline_rt64}/src" "${_baseline_rt64}/src/contrib"
    "${_baseline_rt64}/src/contrib/hlslpp/include" "${_baseline_rt64}/src/contrib/plume")
add_test(NAME baseline_camera_float COMMAND baseline_camera_float_test)
# F4 player correspondence rows: collector against synthetic RT64 draw data and frame maps.
add_executable(baseline_rt64_player_rows_test tests/baseline_rt64_player_rows_test.cpp)
target_link_libraries(baseline_rt64_player_rows_test PRIVATE rt64)
if(NOT _baseline_elf)
    target_link_directories(baseline_rt64_player_rows_test PRIVATE "${_baseline_sdl}/lib/x64")
endif()
target_compile_definitions(baseline_rt64_player_rows_test PRIVATE HLSL_CPU NOMINMAX)
target_compile_options(baseline_rt64_player_rows_test PRIVATE -UNDEBUG)
target_include_directories(baseline_rt64_player_rows_test PRIVATE src src/main src/game
    "${_baseline_rt64}/src" "${_baseline_rt64}/src/hle" "${_baseline_rt64}/src/render"
    "${_baseline_rt64}/src/common" "${_baseline_rt64}/src/contrib"
    "${_baseline_rt64}/src/contrib/hlslpp/include" "${_baseline_rt64}/src/contrib/plume")
add_test(NAME baseline_rt64_player_rows COMMAND baseline_rt64_player_rows_test)
# Finite native worker-ownership fixtures over the player's own patched runtime threads.cpp and mesgqueue.cpp.
set(_baseline_lifecycle_sources "${RUNTIME_ROOT}/ultramodern/src/threads.cpp" "${RUNTIME_ROOT}/ultramodern/src/mesgqueue.cpp")
# The player's guest-clock timer (ultramodern) and saver (librecomp) objects need these owners.
add_executable(continuous_lifecycle_test tests/continuous_lifecycle_test.cpp
    ${_baseline_lifecycle_sources} src/main/runtime_lifecycle.cpp src/main/virtual_clock.cpp src/main/runtime_save_root.cpp)
# Copy the selected native target's effective settings, without duplicating
# inherited directory options or changing any shared target property.
foreach(_property IN ITEMS COMPILE_OPTIONS COMPILE_DEFINITIONS CXX_STANDARD
    CXX_STANDARD_REQUIRED CXX_EXTENSIONS MSVC_RUNTIME_LIBRARY POSITION_INDEPENDENT_CODE)
    get_target_property(_native_property ultramodern ${_property})
    if(NOT _native_property STREQUAL "_native_property-NOTFOUND")
        set_property(TARGET continuous_lifecycle_test PROPERTY ${_property} "${_native_property}")
    endif()
endforeach()
get_target_property(_native_includes ultramodern INCLUDE_DIRECTORIES)
target_include_directories(continuous_lifecycle_test BEFORE PRIVATE ${_native_includes} "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
set_source_files_properties(tests/continuous_lifecycle_test.cpp PROPERTIES
    COMPILE_DEFINITIONS TOOIE_BASELINE_LIFECYCLE_NO_TIMERS=1)
target_link_libraries(continuous_lifecycle_test PRIVATE librecomp ultramodern
    Threads::Threads ${_baseline_platform_libraries})
set_target_properties(continuous_lifecycle_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
if(MSVC)
    target_link_options(continuous_lifecycle_test PRIVATE "/MAP:${_baseline_executable_dir}/continuous_lifecycle_test.map")
endif()
foreach(mode IN ITEMS normal parked failure create-stop external-wait real-yield restart-waiters)
    add_test(NAME continuous_lifecycle_${mode} COMMAND continuous_lifecycle_test ${mode})
    set_tests_properties(continuous_lifecycle_${mode} PROPERTIES TIMEOUT 15)
endforeach()

set(_baseline_save_child "${RUNTIME_ROOT}/librecomp/src/pi.cpp")
# The fixture includes the current selected PI source and checks its save behavior.
# Lazy archives must supply no second PI owner.
add_executable(continuous_save_drain_test tests/continuous_save_drain_test.cpp
    src/main/runtime_lifecycle.cpp src/main/runtime_save_root.cpp)
target_sources(continuous_save_drain_test PRIVATE src/main/virtual_clock.cpp)
set_source_files_properties(tests/continuous_save_drain_test.cpp PROPERTIES
    COMPILE_DEFINITIONS "TOOIE_SAVE_RUNTIME_SOURCE=\"${_baseline_save_child}\"")
foreach(_property IN ITEMS COMPILE_OPTIONS COMPILE_DEFINITIONS CXX_STANDARD
    CXX_STANDARD_REQUIRED CXX_EXTENSIONS MSVC_RUNTIME_LIBRARY POSITION_INDEPENDENT_CODE)
    get_target_property(_native_property librecomp ${_property})
    if(NOT _native_property STREQUAL "_native_property-NOTFOUND")
        set_property(TARGET continuous_save_drain_test PROPERTY ${_property} "${_native_property}")
    endif()
endforeach()
get_target_property(_native_includes librecomp INCLUDE_DIRECTORIES)
target_include_directories(continuous_save_drain_test BEFORE PRIVATE ${_native_includes} "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
target_link_libraries(continuous_save_drain_test PRIVATE librecomp ultramodern
    Threads::Threads ${_baseline_platform_libraries})
set_target_properties(continuous_save_drain_test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
if(MSVC)
    target_link_options(continuous_save_drain_test PRIVATE "/MAP:${_baseline_executable_dir}/continuous_save_drain_test.map")
endif()
foreach(mode IN ITEMS final-write wait-producer disabled empty write-failure owned-admitted owned-refused startup-held owned-failure save-path-config)
    # Each run creates and uses a fresh child of the run parent; earlier evidence is kept.
    add_test(NAME continuous_save_drain_${mode} COMMAND continuous_save_drain_test ${mode}
        "${CMAKE_BINARY_DIR}/baseline/save-drain-fixture")
    set_tests_properties(continuous_save_drain_${mode} PROPERTIES TIMEOUT 15)
endforeach()

# Ordinary wait plus late save over the player's patched runtime sources.
set(_ws_dir "${CMAKE_BINARY_DIR}/baseline/wait-save-composition")
set(_ws_threads "${RUNTIME_ROOT}/ultramodern/src/threads.cpp")
set(_ws_mesgqueue "${RUNTIME_ROOT}/ultramodern/src/mesgqueue.cpp")
set(_ws_pi "${RUNTIME_ROOT}/librecomp/src/pi.cpp")
add_custom_command(
    OUTPUT "${_ws_dir}/mesgqueue.cpp" "${_ws_dir}/runtime_lifecycle.cpp"
    BYPRODUCTS "${_ws_dir}/manifest.json"
    COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_SOURCE_DIR}/tools/baseline/prepare_wait_save_composition_fixture.py"
        --source-root "${CMAKE_SOURCE_DIR}"
        --binary-root "${CMAKE_BINARY_DIR}"
        --mesgqueue "${_ws_mesgqueue}"
        --output-directory "${_ws_dir}"
    DEPENDS tools/baseline/prepare_wait_save_composition_fixture.py
        "${_ws_mesgqueue}"
        src/main/runtime_lifecycle.cpp
    VERBATIM)
add_executable(continuous_wait_save_composition_test
    tests/continuous_wait_save_composition_test.cpp
    "${_ws_threads}" "${_ws_dir}/mesgqueue.cpp"
    "${_ws_dir}/runtime_lifecycle.cpp" src/main/runtime_save_root.cpp
    # The player's guest-clock timer in ultramodern needs the virtual clock owner.
    src/main/virtual_clock.cpp)
set_source_files_properties(tests/continuous_wait_save_composition_test.cpp
    PROPERTIES COMPILE_DEFINITIONS
    "TOOIE_SAVE_RUNTIME_SOURCE=\"${_ws_pi}\";TOOIE_BASELINE_LIFECYCLE_NO_TIMERS=1")
foreach(_property IN ITEMS COMPILE_OPTIONS COMPILE_DEFINITIONS CXX_STANDARD
        CXX_STANDARD_REQUIRED CXX_EXTENSIONS MSVC_RUNTIME_LIBRARY POSITION_INDEPENDENT_CODE)
    get_target_property(_native_property librecomp ${_property})
    if(NOT _native_property STREQUAL "_native_property-NOTFOUND")
        set_property(TARGET continuous_wait_save_composition_test
            PROPERTY ${_property} "${_native_property}")
    endif()
endforeach()
get_target_property(_ws_lib_includes librecomp INCLUDE_DIRECTORIES)
get_target_property(_ws_ultra_includes ultramodern INCLUDE_DIRECTORIES)
target_include_directories(continuous_wait_save_composition_test BEFORE PRIVATE
    ${_ws_lib_includes} ${_ws_ultra_includes} "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
target_link_libraries(continuous_wait_save_composition_test PRIVATE
    librecomp ultramodern Threads::Threads ${_baseline_platform_libraries})
set_target_properties(continuous_wait_save_composition_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${_ws_dir}")
_baseline_link_map(continuous_wait_save_composition_test "${_ws_dir}/continuous_wait_save_composition_test.map")
add_test(NAME continuous_wait_save_composition
    COMMAND continuous_wait_save_composition_test "${_ws_dir}/runs")
set_tests_properties(continuous_wait_save_composition PROPERTIES TIMEOUT 15)
foreach(_storage_test IN ITEMS baseline_pack_settings_test stored_rom_test state_mod_test)
    add_executable(${_storage_test} tests/${_storage_test}.cpp
        src/main/runtime_lifecycle.cpp src/main/virtual_clock.cpp src/main/runtime_save_root.cpp)
    target_compile_features(${_storage_test} PRIVATE cxx_std_20)
    target_include_directories(${_storage_test} BEFORE PRIVATE
        $<TARGET_PROPERTY:librecomp,INCLUDE_DIRECTORIES>
        "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
    target_compile_definitions(${_storage_test} PRIVATE $<TARGET_PROPERTY:librecomp,COMPILE_DEFINITIONS>)
    target_link_libraries(${_storage_test} PRIVATE librecomp ultramodern Threads::Threads ${_baseline_platform_libraries})
    set_target_properties(${_storage_test} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
endforeach()
# Manual integration check with an independently built sample. No NRM needed by the regular suite.
set_target_properties(state_mod_test PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(baseline_pack_settings_test PRIVATE src/main/texture_pack_menu.cpp)
foreach(mode IN ITEMS round-trip read-errors write-errors selection end editor)
    add_test(NAME baseline_pack_settings_${mode} COMMAND baseline_pack_settings_test ${mode}
        "${CMAKE_BINARY_DIR}/baseline/pack-settings")
    set_tests_properties(baseline_pack_settings_${mode} PROPERTIES TIMEOUT 20)
endforeach()
add_test(NAME stored_rom COMMAND stored_rom_test "${CMAKE_BINARY_DIR}/baseline/stored-rom")
set_tests_properties(stored_rom PROPERTIES TIMEOUT 15)

add_test(NAME runtime_build_paths COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_SOURCE_DIR}/tests/runtime_build_paths_test.py")

# Real maintained generic demo render preparation, with controlled original-service boundaries.
add_executable(baseline_demo_render_test tests/demo_render_test.cpp patches/demo_render.c)
target_include_directories(baseline_demo_render_test PRIVATE "${CMAKE_SOURCE_DIR}/patches")
target_compile_features(baseline_demo_render_test PRIVATE cxx_std_20)
add_test(NAME baseline_demo_render COMMAND baseline_demo_render_test)

# Actual guest draw-owner selector, including camera-relative intro actors.
add_executable(baseline_bk_draw_owner_test tests/bk_draw_owner_test.cpp)
target_compile_features(baseline_bk_draw_owner_test PRIVATE cxx_std_20)
add_test(NAME baseline_bk_draw_owner COMMAND baseline_bk_draw_owner_test)
