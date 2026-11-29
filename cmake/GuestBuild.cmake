# Ordinary guest build (BK CMakeLists.txt/patches/Makefile pattern). Two generated inputs, both ordinary build outputs:
#   1. Original translation: N64Recomp over the decompressed ROM with config/tooie_original.toml.in -> guest/original.
#   2. Guest patch: each source in cmake/GuestSources.cmake -> clang object (compiler depfile) -> one ld.lld link with
#      patches/camera/render_bridge.ld -> boot.elf -> N64Recomp strict patch mode (config/tooie_patch.toml.in) ->
#      boot.c, boot.bin, recomp_overlays.inl, funcs.h -> file_to_c. Native code reads no linked guest address: guest
#      owners pass their report values through the existing imports (include/frame_report.h).
# Configure only describes this graph. The one exception is a missing original translation, which configure runs once
# (input preparation, like BK running N64Recomp on the ROM before CMake) so that the generated file list is known.
include_guard(GLOBAL)
if(POLICY CMP0116)
    cmake_policy(SET CMP0116 NEW)
endif()
set(TOOIE_GUEST_DIR "${CMAKE_BINARY_DIR}/guest")
set(TOOIE_GUEST_PATCH_DIR "${TOOIE_GUEST_DIR}/patch")
set(TOOIE_GUEST_ORIGINAL_DIR "${TOOIE_GUEST_DIR}/original")
file(MAKE_DIRECTORY "${TOOIE_GUEST_PATCH_DIR}/obj" "${TOOIE_GUEST_ORIGINAL_DIR}")
set(_guest_llvm "${TOOIE_DEPS_ROOT}/LLVM-19.1.3-Windows-X64/bin")
set(_guest_clang "${_guest_llvm}/clang.exe")
set(_guest_lld "${_guest_llvm}/ld.lld.exe")
# Built once with the native Windows toolchain, shared by all player build trees.
set(TOOIE_GUEST_N64RECOMP "${CMAKE_SOURCE_DIR}/build/native-codegen/N64Recomp.exe" CACHE FILEPATH
    "Native corrected N64Recomp executable")
set(TOOIE_GUEST_ROM "${TOOIE_DEPS_ROOT}/banjo-tooie/decompressed.us.z64" CACHE FILEPATH "Decompressed original ROM")
foreach(_guest_tool IN ITEMS "${_guest_clang}" "${_guest_lld}" "${TOOIE_GUEST_N64RECOMP}"
        "${TOOIE_GUEST_ROM}" "${CMAKE_SOURCE_DIR}/config/selected.syms.toml" "${CMAKE_SOURCE_DIR}/config/overlay-ids.txt"
        "${CMAKE_SOURCE_DIR}/config/guest_data.syms.toml")
    if(NOT EXISTS "${_guest_tool}")
        message(FATAL_ERROR "Guest build input missing: ${_guest_tool} (bootstrap dependencies and prepare the original inputs)")
    endif()
endforeach()

# The TOML reader accepts Windows absolute paths written with forward slashes.
file(TO_CMAKE_PATH "${TOOIE_GUEST_ROM}" TOOIE_GUEST_ROM_PATH)
set(TOOIE_GUEST_SYMS "${CMAKE_SOURCE_DIR}/config/selected.syms.toml")
set(TOOIE_GUEST_DATA_SYMS "${CMAKE_SOURCE_DIR}/config/guest_data.syms.toml")
set(TOOIE_GUEST_OVERLAY_IDS "${CMAKE_SOURCE_DIR}/config/overlay-ids.txt")
set(TOOIE_GUEST_ORIGINAL_OUT "${TOOIE_GUEST_ORIGINAL_DIR}")
set(TOOIE_GUEST_PATCH_OUT "${TOOIE_GUEST_PATCH_DIR}")
set(TOOIE_GUEST_PATCH_ELF "${TOOIE_GUEST_PATCH_OUT}/boot.elf")
set(TOOIE_GUEST_PATCH_BIN "${TOOIE_GUEST_PATCH_OUT}/boot.bin")
configure_file("${CMAKE_SOURCE_DIR}/config/tooie_original.toml.in" "${TOOIE_GUEST_DIR}/original.toml" @ONLY)
configure_file("${CMAKE_SOURCE_DIR}/config/tooie_patch.toml.in" "${TOOIE_GUEST_DIR}/patch.toml" @ONLY)

# 1. Original translation.
set(_guest_original_inputs "${TOOIE_GUEST_DIR}/original.toml" "${CMAKE_SOURCE_DIR}/config/tooie_original.toml.in" "${TOOIE_GUEST_ROM}"
    "${CMAKE_SOURCE_DIR}/config/selected.syms.toml" "${CMAKE_SOURCE_DIR}/config/overlay-ids.txt" "${TOOIE_GUEST_N64RECOMP}")
if(NOT EXISTS "${TOOIE_GUEST_ORIGINAL_DIR}/recomp_overlays.inl")
    message(STATUS "Guest build: translating the original game once (input preparation)")
    execute_process(COMMAND "${TOOIE_GUEST_N64RECOMP}" "${TOOIE_GUEST_DIR}/original.toml" RESULT_VARIABLE _guest_original_result
        OUTPUT_FILE "${TOOIE_GUEST_DIR}/original-translation.log" ERROR_FILE "${TOOIE_GUEST_DIR}/original-translation.log")
    if(NOT _guest_original_result EQUAL 0)
        message(FATAL_ERROR "Original translation failed; see ${TOOIE_GUEST_DIR}/original-translation.log")
    endif()
endif()
file(GLOB TOOIE_GUEST_ORIGINAL_SOURCES CONFIGURE_DEPENDS "${TOOIE_GUEST_ORIGINAL_DIR}/funcs_*.c")
add_custom_command(OUTPUT "${TOOIE_GUEST_ORIGINAL_DIR}/recomp_overlays.inl" "${TOOIE_GUEST_ORIGINAL_DIR}/funcs.h"
        "${TOOIE_GUEST_ORIGINAL_DIR}/lookup.cpp"
    BYPRODUCTS ${TOOIE_GUEST_ORIGINAL_SOURCES}
    COMMAND "${TOOIE_GUEST_N64RECOMP}" "${TOOIE_GUEST_DIR}/original.toml"
    DEPENDS ${_guest_original_inputs}
    COMMENT "Translating the original game (N64Recomp)" VERBATIM)
add_custom_target(TooieOriginalTranslation DEPENDS "${TOOIE_GUEST_ORIGINAL_DIR}/recomp_overlays.inl"
    "${TOOIE_GUEST_ORIGINAL_DIR}/funcs.h")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
# 2. Guest patch objects, link, translation, embedding and exported addresses.
set(TOOIE_GUEST_OBJECTS)
function(tooie_guest_object name source)
    set(_object "${TOOIE_GUEST_PATCH_DIR}/obj/${name}.o")
    add_custom_command(OUTPUT "${_object}"
        COMMAND "${_guest_clang}" ${TOOIE_GUEST_FLAGS} ${ARGN} -MMD -MF "${_object}.d" -c "${CMAKE_SOURCE_DIR}/${source}" -o "${_object}"
        DEPENDS "${CMAKE_SOURCE_DIR}/${source}" "${_guest_clang}"
        DEPFILE "${_object}.d"
        COMMENT "Guest C ${source} -> ${name}.o" VERBATIM)
    set(TOOIE_GUEST_OBJECTS ${TOOIE_GUEST_OBJECTS} "${_object}" PARENT_SCOPE)
endfunction()
include("${CMAKE_CURRENT_LIST_DIR}/GuestSources.cmake")
set(_guest_script "${CMAKE_SOURCE_DIR}/patches/camera/render_bridge.ld")
add_custom_command(OUTPUT "${TOOIE_GUEST_PATCH_DIR}/boot.elf" "${TOOIE_GUEST_PATCH_DIR}/boot.map"
    COMMAND "${_guest_lld}" -m elf32btsmip -T "${_guest_script}" -Map "${TOOIE_GUEST_PATCH_DIR}/boot.map"
        --unresolved-symbols=ignore-all --emit-relocs --orphan-handling=error ${TOOIE_GUEST_OBJECTS}
        -o "${TOOIE_GUEST_PATCH_DIR}/boot.elf"
    DEPENDS ${TOOIE_GUEST_OBJECTS} "${_guest_script}" "${_guest_lld}"
    COMMENT "Linking guest patch boot.elf" VERBATIM)
set(TOOIE_GUEST_PATCH_OUTPUTS "${TOOIE_GUEST_PATCH_DIR}/boot.c" "${TOOIE_GUEST_PATCH_DIR}/boot.bin"
    "${TOOIE_GUEST_PATCH_DIR}/recomp_overlays.inl" "${TOOIE_GUEST_PATCH_DIR}/funcs.h")
add_custom_command(OUTPUT ${TOOIE_GUEST_PATCH_OUTPUTS}
    COMMAND "${TOOIE_GUEST_N64RECOMP}" "${TOOIE_GUEST_DIR}/patch.toml"
    DEPENDS "${TOOIE_GUEST_PATCH_DIR}/boot.elf" "${TOOIE_GUEST_DIR}/patch.toml" "${CMAKE_SOURCE_DIR}/config/tooie_patch.toml.in"
        "${CMAKE_SOURCE_DIR}/config/selected.syms.toml" "${CMAKE_SOURCE_DIR}/config/guest_data.syms.toml" "${TOOIE_GUEST_N64RECOMP}"
    COMMENT "Translating guest patch boot.elf (N64Recomp strict patch mode)" VERBATIM)
add_custom_target(TooieGuestPatch DEPENDS ${TOOIE_GUEST_PATCH_OUTPUTS})
