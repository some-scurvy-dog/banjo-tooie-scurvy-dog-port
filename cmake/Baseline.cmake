# The player has one fixed composition (BK has no composition switches). These former cache options selected it;
# an old cache that still sets one OFF is refused so it cannot imply an alternative engine.
foreach(_baseline_fixed IN ITEMS CAMERA_IDENTITY PLAYER RENDER_BRIDGE SILO_CANDIDATE NPC665 CPU625 BACKPACK621 HEAP_PATCH HOST VI_CONTROLLER_CYCLE TERMINAL_FENCE SAVE_COMPOSITION BOOT_PI CORE1_PUBLICATION RT64_GENERIC_FIXES MATRIX_TRACE RENDERER_CANDIDATE_OUTPUT)
    if(DEFINED CACHE{TOOIE_BASELINE_${_baseline_fixed}} AND NOT "$CACHE{TOOIE_BASELINE_${_baseline_fixed}}")
        message(FATAL_ERROR "TOOIE_BASELINE_${_baseline_fixed}=OFF is retired: the player composition is fixed; remove it from the cache")
    endif()
endforeach()
if(TOOIE_QUALIFICATION)
    message(FATAL_ERROR "TOOIE_QUALIFICATION is retired: the legacy fixtures needed the retired prepared guest; "
        "tests register under BUILD_TESTING")
endif()
if(WIN32)
    set(_baseline_elf OFF)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64" AND NOT MSVC)
    # Linux qualifies only x86_64 ELF/GNU ar/GNU bfd maps; Windows evidence never applies.
    set(_baseline_elf ON)
else()
    message(FATAL_ERROR "The reviewed baseline carrier supports Windows or Linux x86_64 only")
endif()
# One linker-map and force-include spelling per toolchain family.
function(_baseline_link_map target path)
    if(_baseline_elf)
        target_link_options(${target} PRIVATE -fuse-ld=bfd "LINKER:-Map=${path}" "LINKER:--cref" "LINKER:--no-demangle")
    else()
        target_link_options(${target} PRIVATE "/MAP:${path}")
    endif()
endfunction()
function(_baseline_force_include target header)
    if(MSVC)
        target_compile_options(${target} PRIVATE "/FI${header}")
    else()
        target_compile_options(${target} PRIVATE -include "${header}")
    endif()
endfunction()
set(TOOIE_DEPS_ROOT "${CMAKE_SOURCE_DIR}/deps" CACHE PATH "Pinned dependency root")
option(TOOIE_BASELINE_PRESENT_TRACE "Select bounded diagnostic present-return trace" OFF)
# Ordinary guest build: original translation and guest patch are build outputs (cmake/GuestBuild.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/GuestBuild.cmake")
set(TOOIE_BASELINE_GENERATED_DIR "${TOOIE_GUEST_ORIGINAL_DIR}")
set(_baseline_bridge_dir "${TOOIE_GUEST_PATCH_DIR}")
set(TOOIE_BASELINE_BOOT_PATCH_DIR "${TOOIE_GUEST_PATCH_DIR}")
set(_baseline_guest ${TOOIE_GUEST_ORIGINAL_SOURCES})
file(REAL_PATH "${CMAKE_BINARY_DIR}" _baseline_build_root)
if(NOT _baseline_guest)
    message(FATAL_ERROR "Missing original translation funcs_*.c in ${TOOIE_GUEST_ORIGINAL_DIR}")
endif()
set(RUNTIME_ROOT "${TOOIE_DEPS_ROOT}/N64ModernRuntime")
set(RUNTIME_RECOMP_INCLUDE "${RUNTIME_ROOT}/N64Recomp/include")
set(_baseline_rt64 "${TOOIE_DEPS_ROOT}/rt64")
if(NOT _baseline_elf)
    # Match the original RT64 Windows CMake's bundled SDL headers/imports/DLL.
    set(_baseline_sdl "${_baseline_rt64}/src/contrib/mupen64plus-win32-deps/SDL2-2.26.3")
    # The DXC runtime pair copied beside the player: the dxc_windows dependency's directory in dependencies.lock.json
    # (tools/bootstrap_dependencies.py verifies that archive when it acquires it).
    file(READ "${CMAKE_SOURCE_DIR}/dependencies.lock.json" _baseline_dxc_lock)
    string(JSON _baseline_dxc_dir GET "${_baseline_dxc_lock}" dependencies dxc_windows directory)
    set(_baseline_dxc "${TOOIE_DEPS_ROOT}/${_baseline_dxc_dir}/bin/x64")
    foreach(_dll IN ITEMS dxcompiler.dll dxil.dll)
        if(NOT EXISTS "${_baseline_dxc}/${_dll}")
            message(FATAL_ERROR "Missing DXC runtime ${_dll} in ${_baseline_dxc}; run tools/bootstrap_dependencies.py")
        endif()
    endforeach()
endif()
find_package(Threads REQUIRED)
if(_baseline_elf)
    # Non-Windows runtime/platform hashing uses OpenSSL, as Dependencies.cmake declares.
    find_package(OpenSSL REQUIRED COMPONENTS Crypto)
endif()
# N64ModernRuntime and RT64 compile directly from their checkouts, as BK compiles its pinned dependency forks:
# tools/bootstrap_dependencies.py checks out each pin with the local commit that applies its maintained patches.
# Configure does not read, rewrite, substitute or check any dependency source; the build compiles what is there.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/dependencies.lock.json")
# Dependency subtrees build only what the player (or an enabled test) links or runs; their own tools and tests stay out
# of ALL.
add_subdirectory("${RUNTIME_ROOT}" "${CMAKE_BINARY_DIR}/runtime" EXCLUDE_FROM_ALL)
target_include_directories(librecomp PUBLIC "${RUNTIME_RECOMP_INCLUDE}")
target_include_directories(ultramodern PUBLIC "${RUNTIME_RECOMP_INCLUDE}")
if(_baseline_elf)
    # Public SDL2 package with RT64's SDL Vulkan window ABI, as NativeHost.cmake selects on Linux.
    find_package(SDL2 2.26 REQUIRED)
    if(TARGET SDL2::SDL2)
        set(_baseline_sdl_link SDL2::SDL2)
    else()
        set(_baseline_sdl_link ${SDL2_LIBRARIES})
    endif()
    set(_baseline_crypto_library OpenSSL::Crypto)
    set(_baseline_timer_library)
    set(_baseline_startup_libraries)
else()
    set(SDL2_INCLUDE_DIRS "${_baseline_sdl}/include")
    set(SDL2_LIBRARIES "${_baseline_sdl}/lib/x64/SDL2.lib")
    set(_baseline_sdl_link "${SDL2_LIBRARIES}")
    set(_baseline_crypto_library bcrypt)
    set(_baseline_timer_library winmm)
    set(_baseline_startup_libraries user32 shell32 ole32 comdlg32)
endif()
set(_baseline_platform_libraries ${_baseline_crypto_library} ${_baseline_timer_library})
set(RT64_STATIC ON CACHE BOOL "Stock static RT64" FORCE)
if(_baseline_elf)
    set(RT64_SDL_WINDOW_VULKAN ON CACHE BOOL "Public SDL Vulkan Linux backend" FORCE)
else()
    set(RT64_SDL_WINDOW_VULKAN OFF CACHE BOOL "Stock Windows backend" FORCE)
endif()
add_subdirectory("${_baseline_rt64}" "${CMAKE_BINARY_DIR}/rt64" EXCLUDE_FROM_ALL)

# The patched RT64 owners (dependency-patches/rt64): workload/owner-index and transform-upload guards, rotation
# interpolation, the extended-GBI projection pop, the projection residual, the matrix trace, Plume's present IDs and the
# minimum host's SDL backend and Inspector. The matrix trace's recorder is project code.
target_include_directories(rt64 PRIVATE "${_baseline_rt64}/src/hle"
    "${_baseline_rt64}/src/render" "${_baseline_rt64}/src/common" "${_baseline_rt64}/src/gbi")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
target_sources(rt64 PRIVATE "${CMAKE_SOURCE_DIR}/src/main/rt64_matrix_trace.cpp")
target_include_directories(rt64 PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game" "${_baseline_rt64}/src"
    "${_baseline_rt64}/src/hle" "${_baseline_rt64}/src/render" "${_baseline_rt64}/src/common")
set(_baseline_adapter_source "${CMAKE_SOURCE_DIR}/src/game/adapters.cpp")
add_library(BaselineRecompiledFuncs STATIC ${_baseline_guest})
add_dependencies(BaselineRecompiledFuncs TooieOriginalTranslation TooieGuestPatch)
target_include_directories(BaselineRecompiledFuncs PRIVATE "${RUNTIME_RECOMP_INCLUDE}" "${TOOIE_BASELINE_GENERATED_DIR}")
target_include_directories(BaselineRecompiledFuncs PRIVATE "${_baseline_bridge_dir}")
target_compile_options(BaselineRecompiledFuncs PRIVATE -fno-strict-aliasing -Wno-unused-variable -Wno-implicit-function-declaration)
# clang-cl otherwise records its full cc1 command line in each raw object's CodeView LF_BUILDINFO (including the
# %INCLUDE%/%EXTERNAL_INCLUDE% system include list and the working directory) and writes the current time into the
# COFF header. The raw qualification snapshot pins the exact object bytes, so both must be deterministic.
if(WIN32 AND CMAKE_C_COMPILER_ID STREQUAL "Clang")
    target_compile_options(BaselineRecompiledFuncs PRIVATE "/clang:-gno-codeview-command-line" /Brepro)
endif()
add_executable(TooieBaseline src/main/main.cpp src/main/devices.cpp)
if(TOOIE_TEST_OPENING_AUDIO)
    target_compile_definitions(TooieBaseline PRIVATE TOOIE_TEST_OPENING_AUDIO=1)
endif()
set_target_properties(rt64 PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/baseline/renderer-candidate-bin")
set(_baseline_executable_dir "${CMAKE_BINARY_DIR}/baseline/player-bin")
set_target_properties(TooieBaseline PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${_baseline_executable_dir}"
    PDB_OUTPUT_DIRECTORY "${_baseline_executable_dir}")
# Stage BK's controller mappings before the first SDL device scan.
set(_controller_database "${_baseline_executable_dir}/recompcontrollerdb.txt")
add_custom_command(OUTPUT "${_controller_database}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${_baseline_executable_dir}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${CMAKE_SOURCE_DIR}/recompcontrollerdb.txt" "${_controller_database}"
    DEPENDS "${CMAKE_SOURCE_DIR}/recompcontrollerdb.txt" VERBATIM)
add_custom_target(TooieControllerDatabase DEPENDS "${_controller_database}")
add_dependencies(TooieBaseline TooieControllerDatabase)
# Retired fixture selections: their lifecycle, external-wait and wait/save fixtures are ordinary tests now. An
# inherited ON in an old cache is refused, not honoured.
foreach(_retired IN ITEMS LIFECYCLE_FIXTURE EXTERNAL_WAIT_FIXTURE SAVE_DRAIN_FIXTURE)
    if(TOOIE_BASELINE_${_retired})
        message(FATAL_ERROR "TOOIE_BASELINE_${_retired} is retired: its fixtures are ordinary tests under BUILD_TESTING; remove it from this cache")
    endif()
endforeach()
# The minimum host excludes the developer comparison Inspector (the retired RENDERER_COMPARISON selection).
if(TOOIE_BASELINE_RENDERER_COMPARISON)
    message(FATAL_ERROR "TOOIE_BASELINE_RENDERER_COMPARISON is retired: the player's minimum host excludes it")
endif()
# Both modes count successful swap-chain presents for F3. Timing and trace
# logging at this boundary are separately gated by TOOIE_RT64_PRESENT_TRACE.
if(TOOIE_BASELINE_PRESENT_TRACE)
    target_compile_definitions(rt64 PRIVATE TOOIE_RT64_PRESENT_TRACE=1)
    target_sources(rt64 PRIVATE "${CMAKE_SOURCE_DIR}/src/main/pacing_present_probe.cpp")
    target_include_directories(rt64 PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game" "${_baseline_rt64}/src"
        "${_baseline_rt64}/src/hle" "${_baseline_rt64}/src/render" "${_baseline_rt64}/src/common")
endif()

# Plume Vulkan (patched plume_vulkan.cpp): per-swap-chain present ID reset (all platforms) and the default-OFF, unverified
# Windows acquire-pacing candidate.
option(TOOIE_BASELINE_RT64_VULKAN_ACQUIRE_PACING "Unverified Windows Vulkan acquire-paced present candidate" OFF)
target_include_directories(plume PRIVATE "${_baseline_rt64}/src/contrib/plume")
if(TOOIE_BASELINE_RT64_VULKAN_ACQUIRE_PACING)
    target_compile_definitions(plume PRIVATE TOOIE_RT64_VULKAN_ACQUIRE_PACING=1)
endif()

target_compile_definitions(TooieBaseline PRIVATE "TOOIE_BASELINE_HOST=1")
target_compile_definitions(BaselineRecompiledFuncs PRIVATE "TOOIE_BASELINE_HOST=1")
# The minimum host's RT64 SDL backend and Inspector are the patched RT64 sources and headers (dependency-patches/rt64).
target_include_directories(TooieBaseline PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game"
    "${CMAKE_SOURCE_DIR}/patches/minimum-host" "${RUNTIME_ROOT}/thirdparty")
target_sources(TooieBaseline PRIVATE src/main/minimum_host.cpp src/main/frontend_render.cpp
    src/game/presentation_config.cpp src/main/settings_menu.cpp
    src/main/details_sample.cpp src/game/details_imports.cpp src/main/game_test.cpp
    src/main/launcher_menu.cpp src/main/details_overlay.cpp src/main/texture_pack_menu.cpp
    src/main/frontend_input_preference.cpp src/main/frontend_config.cpp src/game/widescreen.cpp)
set(_ui_font_source "${CMAKE_CURRENT_BINARY_DIR}/ui_font.cpp")
add_custom_command(OUTPUT "${_ui_font_source}"
    COMMAND "${CMAKE_COMMAND}" "-DINPUT=${CMAKE_SOURCE_DIR}/assets/InterVariable.ttf"
        "-DOUTPUT=${_ui_font_source}" -P "${CMAKE_SOURCE_DIR}/cmake/EmbedUiFont.cmake"
    DEPENDS assets/InterVariable.ttf cmake/EmbedUiFont.cmake VERBATIM)
target_sources(TooieBaseline PRIVATE "${_ui_font_source}")
if(NOT TOOIE_PLAYER_VERSION)
    message(FATAL_ERROR "TOOIE_PLAYER_VERSION must be declared before the baseline include")
endif()
# Small generated identity only; build reports belong to packaging.
set(_player_generated "${CMAKE_BINARY_DIR}/baseline/player")
file(CONFIGURE OUTPUT "${_player_generated}/player_version.hpp" CONTENT [[
#pragma once
namespace baseline::player::build {
inline constexpr char product[] = "Banjo-Tooie: Scurvy Dog Port";
inline constexpr char version[] = "@TOOIE_PLAYER_VERSION@";
}
]] @ONLY)
if(_baseline_elf)
    set(_baseline_player_startup src/main/player_startup_posix.cpp)
    target_link_libraries(TooieBaseline PRIVATE nfd)
else()
    set(_baseline_player_startup src/main/player_startup.cpp)
endif()
list(APPEND _baseline_player_startup src/main/player_startup_common.cpp)
target_sources(TooieBaseline PRIVATE ${_baseline_player_startup} src/main/issue_evidence.cpp)
target_include_directories(TooieBaseline PRIVATE "${_player_generated}")
target_compile_definitions(TooieBaseline PRIVATE BASELINE_PLAYER=1)
target_sources(TooieBaseline PRIVATE src/main/state_mod.cpp)
if(MSVC)
    # Preserve distinct translated function addresses, as in BK.
    target_link_options(TooieBaseline PRIVATE /OPT:NOICF)
endif()
if(_baseline_elf)
    set_target_properties(TooieBaseline PROPERTIES OUTPUT_NAME BanjoTooieScurvyDogPort)
else()
    target_link_libraries(TooieBaseline PRIVATE ${_baseline_startup_libraries})
    # Double-click play opens no console; diagnostics go to the profile log.
    set_target_properties(TooieBaseline PROPERTIES OUTPUT_NAME BanjoTooieScurvyDogPort WIN32_EXECUTABLE TRUE)
    target_link_options(TooieBaseline PRIVATE /ENTRY:mainCRTStartup)
    # Release-family PDB reference without the build machine's absolute path.
    target_link_options(TooieBaseline PRIVATE "/PDBALTPATH:%_PDB%")
endif()
# rom_read_word keeps its raw row and is link-interposed by src/game/rom_pio_provider.c, which is defined only under
# BASELINE_ROM_PIO_BRIDGE (the VI arm); without it the raw hardware-facing original would be the only definition.
target_compile_definitions(TooieBaseline PRIVATE
    BASELINE_HEAP_PATCH=1
    BASELINE_RENDERER_COMPARISON=0)
foreach(_retired IN ITEMS MODEL_LABEL_EXPERIMENT MODEL_LABEL_EMIT CORE1_STOP CORE1_INIT MAIN_ENTRY_STOP CIC_READ_STOP ROM_PIO_STOP ROM_PIO_BRIDGE VI_CREATE_OFF VI_FIRST_EVENT_OFF VI_STATUS_RETURN VI_WORKER_CYCLE VI_MAIN_PRELOADER VI_CORE2_PUBLICATION VI_POST_CORE2_PREFIX VI_SCHEDULER_START VI_SCHEDULER_EVENT VI_INPUT_PREFIX VI_TIMER_OWNERSHIP)
    if(TOOIE_BASELINE_${_retired})
        message(FATAL_ERROR "Retired baseline terminal selection TOOIE_BASELINE_${_retired}; use its historical source/corpus")
    endif()
endforeach()
# The native services the translated original and the guest patch call: ROM transport, the overlay dispatcher
# (recomp_syscall_handler), SI/VI/accessory runtime services and generated-table registration.
target_sources(TooieBaseline PRIVATE "${_baseline_adapter_source}"
    "${CMAKE_SOURCE_DIR}/src/game/overlay_dispatch.cpp"
    "${CMAKE_SOURCE_DIR}/src/game/rom_pio_provider.c"
    "${CMAKE_SOURCE_DIR}/src/main/native_registration.cpp")
target_compile_definitions(TooieBaseline PRIVATE BASELINE_IMPORT_recomp_syscall_handler=1)
# Ignored names are absent from generated funcs.h; retain exact ABI declarations.
if(MSVC)
    target_compile_options(BaselineRecompiledFuncs PRIVATE "/FI${CMAKE_SOURCE_DIR}/src/game/adapters.h")
else()
    target_compile_options(BaselineRecompiledFuncs PRIVATE -include "${CMAKE_SOURCE_DIR}/src/game/adapters.h")
endif()
target_sources(TooieBaseline PRIVATE src/game/ipl3_boot_state.cpp)
# The maintained SI provider is an ordinary compiled source; its extern-C provider contract is checked by
# compilation/link and baseline_si_observation, not by a historical source digest.
target_sources(TooieBaseline PRIVATE src/main/si_adapter.cpp)
target_include_directories(TooieBaseline PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
target_compile_definitions(TooieBaseline PRIVATE BASELINE_CORE1_INIT=1 BASELINE_CIC_OBSERVER=1 BASELINE_ROM_PIO_BRIDGE=1 BASELINE_VI_CONTROLLER_CYCLE=1)
# The runtime's repaired translation units (events, timer, threads, threadqueue, mesgqueue, dp, recomp,
# ultra_translation, overlays, pi) and its DP freeze gate (ultramodern/dp-freeze.hpp) are the prepared N64ModernRuntime
# checkout's own sources (dependency-patches/runtime); its targets compile them unchanged.
target_sources(TooieBaseline PRIVATE src/main/virtual_clock.cpp)
target_sources(TooieBaseline PRIVATE src/main/runtime_save_root.cpp)
target_compile_definitions(TooieBaseline PRIVATE BASELINE_SAVE_COMPOSITION=1)
# The maintained lifecycle owner is an ordinary compiled source (no historical source digest).
target_sources(TooieBaseline PRIVATE src/main/runtime_lifecycle.cpp)
target_compile_definitions(TooieBaseline PRIVATE BASELINE_TERMINAL_FENCE=1)
foreach(_target IN ITEMS ultramodern librecomp)
    target_include_directories(${_target} PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
endforeach()
if(MSVC OR _baseline_elf)
    set(_baseline_map "${_baseline_executable_dir}/TooieBaseline.map")
    _baseline_link_map(TooieBaseline "${_baseline_map}")
endif()
target_sources(TooieBaseline PRIVATE src/game/tooie_audio_rsp.cpp src/main/platform_support.cpp generated/audio_mission01/tooie_audio_rsp_generated.cpp)
target_include_directories(TooieBaseline PRIVATE generated/audio_mission01)
if(MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64|X86)$")
    set_source_files_properties(generated/audio_mission01/tooie_audio_rsp_generated.cpp PROPERTIES COMPILE_OPTIONS "/clang:-msse4.1")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64|i.86)$")
    set_source_files_properties(generated/audio_mission01/tooie_audio_rsp_generated.cpp PROPERTIES COMPILE_OPTIONS "-msse4.1")
endif()
find_package(Threads REQUIRED)
target_include_directories(TooieBaseline PRIVATE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/main" "${CMAKE_SOURCE_DIR}/src/game")
target_compile_definitions(TooieBaseline PRIVATE BASELINE_CORE1_PUBLICATION=1)
target_compile_definitions(TooieBaseline PRIVATE BASELINE_BOOT_PI=1)
add_library(BaselineBootPatch STATIC "${TOOIE_GUEST_PATCH_DIR}/boot.c")
add_dependencies(BaselineBootPatch TooieGuestPatch TooieOriginalTranslation)
target_include_directories(BaselineBootPatch PRIVATE "${RUNTIME_RECOMP_INCLUDE}" "${TOOIE_BASELINE_GENERATED_DIR}"
    "${CMAKE_SOURCE_DIR}/patches/minimum-host")
target_compile_options(BaselineBootPatch PRIVATE -fno-strict-aliasing)
# Generated patch calls use the guest names of these runtime services; bind them to the runtime (rdram, ctx) adapters.
target_compile_definitions(BaselineBootPatch PRIVATE
    osCreateMesgQueue=osCreateMesgQueue_recomp osDpGetStatus=osDpGetStatus_recomp osGetThreadPri=osGetThreadPri_recomp
    osRecvMesg=osRecvMesg_recomp osSetThreadPri=osSetThreadPri_recomp osViBlack=osViBlack_recomp
    osViGetCurrentFramebuffer=osViGetCurrentFramebuffer_recomp osViGetNextFramebuffer=osViGetNextFramebuffer_recomp
    osViSwapBuffer=osViSwapBuffer_recomp osVirtualToPhysical=osVirtualToPhysical_recomp
    osWritebackDCache=osWritebackDCache_recomp osYieldThread=osYieldThread_recomp)
if(MSVC)
    target_compile_options(BaselineBootPatch PRIVATE "/FI${TOOIE_BASELINE_GENERATED_DIR}/funcs.h")
else()
    target_compile_options(BaselineBootPatch PRIVATE -include "${TOOIE_BASELINE_GENERATED_DIR}/funcs.h")
endif()
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/baseline/baseline_boot_patch_bin.c" "${CMAKE_BINARY_DIR}/baseline/baseline_boot_patch_bin.h"
    COMMAND $<TARGET_FILE:file_to_c> "${TOOIE_GUEST_PATCH_DIR}/boot.bin" baseline_boot_patch_bin
        "${CMAKE_BINARY_DIR}/baseline/baseline_boot_patch_bin.c" "${CMAKE_BINARY_DIR}/baseline/baseline_boot_patch_bin.h"
    DEPENDS "${TOOIE_GUEST_PATCH_DIR}/boot.bin" file_to_c VERBATIM)
target_sources(TooieBaseline PRIVATE "${CMAKE_BINARY_DIR}/baseline/baseline_boot_patch_bin.c" "${CMAKE_BINARY_DIR}/baseline/baseline_boot_patch_bin.h")
target_include_directories(TooieBaseline PRIVATE "${CMAKE_BINARY_DIR}/baseline")
target_compile_definitions(TooieBaseline PRIVATE BASELINE_BOOT_PATCH=1
    "BASELINE_BOOT_PATCH_REGISTRY=\"${TOOIE_GUEST_PATCH_DIR}/recomp_overlays.inl\"")
target_link_libraries(TooieBaseline PRIVATE BaselineBootPatch)
add_dependencies(TooieBaseline TooieGuestPatch TooieOriginalTranslation)
if(TARGET BaselineBootPatch)
    target_compile_definitions(BaselineBootPatch PRIVATE "TOOIE_BASELINE_HOST=1")
endif()
target_compile_definitions(TooieBaseline PRIVATE "BASELINE_RENDER_BRIDGE=1")
target_compile_definitions(TooieBaseline PRIVATE "BASELINE_RENDER_SILO=1")
target_compile_definitions(TooieBaseline PRIVATE "BASELINE_CAMERA_IDENTITY=1")
target_include_directories(rt64 PRIVATE "${CMAKE_SOURCE_DIR}/patches/silo")
target_compile_definitions(BaselineRecompiledFuncs PRIVATE "BASELINE_CAMERA_IDENTITY=1")
target_compile_definitions(BaselineRecompiledFuncs PRIVATE "BASELINE_RENDER_BRIDGE=1")
# The selected composition (cmake/GuestSources.cmake builds exactly these owners).
set(_baseline_quiet_trot ON)
set(_baseline_trot_toggle ON)
set(_baseline_flap_flip ON)
set(_baseline_first_person_aim ON)
target_include_directories(TooieBaseline PRIVATE "${TOOIE_BASELINE_GENERATED_DIR}" "${_baseline_bridge_dir}")
target_include_directories(TooieBaseline PRIVATE
    "${TOOIE_BASELINE_GENERATED_DIR}" "${RUNTIME_RECOMP_INCLUDE}" "${SDL2_INCLUDE_DIRS}"
    "${_baseline_rt64}/include" "${_baseline_rt64}/src" "${_baseline_rt64}/src/contrib"
    "${_baseline_rt64}/src/contrib/plume" "${_baseline_rt64}/src/contrib/hlslpp/include"
    "${_baseline_rt64}/src/contrib/mupen64plus-core/src/api"
    "${_baseline_rt64}/src/contrib/imgui" "${_baseline_rt64}/src/contrib/dxc/inc")
target_compile_definitions(TooieBaseline PRIVATE SDL_MAIN_HANDLED HLSL_CPU NOMINMAX __PRFCHWINTRIN_H)
target_compile_definitions(TooieBaseline PRIVATE "BASELINE_QUIET_TROT=$<BOOL:${_baseline_quiet_trot}>"
    "BASELINE_TROT_TOGGLE=$<BOOL:${_baseline_trot_toggle}>"
    "BASELINE_FIRST_PERSON_AIM=$<BOOL:${_baseline_first_person_aim}>"
    "BASELINE_FLAP_FLIP=$<BOOL:${_baseline_flap_flip}>")
target_link_libraries(TooieBaseline PRIVATE BaselineRecompiledFuncs librecomp ultramodern rt64
    Threads::Threads ${_baseline_sdl_link} ${_baseline_platform_libraries})

if(NOT _baseline_elf)
    # Original RT64 exposes bare SDL2/SDL2main imports from its directory scope.
    target_link_directories(TooieBaseline PRIVATE "${_baseline_sdl}/lib/x64")
    add_custom_command(TARGET TooieBaseline POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_sdl}/lib/x64/SDL2.dll" "$<TARGET_FILE_DIR:TooieBaseline>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_dxc}/dxcompiler.dll" "$<TARGET_FILE_DIR:TooieBaseline>"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${_baseline_dxc}/dxil.dll" "$<TARGET_FILE_DIR:TooieBaseline>"
        VERBATIM)
endif()
message(STATUS "Baseline: original translation ${TOOIE_GUEST_ORIGINAL_DIR}; guest patch ${TOOIE_GUEST_PATCH_DIR}")
