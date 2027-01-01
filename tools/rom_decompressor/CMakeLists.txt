cmake_minimum_required(VERSION 3.25)
project(TooieRomDecompressor LANGUAGES CXX)

# Compile the tool shipped by the pinned decomp using its own utility sources.
set(TOOIE_DEPS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../deps" CACHE PATH "Prepared dependencies")
set(sources "${TOOIE_DEPS_ROOT}/banjo-tooie/tools")
add_executable(rom_decompressor
    "${sources}/rom_decompressor.cpp" "${sources}/tooie_utils.cpp" "${sources}/fmt/src/format.cc")
target_compile_features(rom_decompressor PRIVATE cxx_std_20)
target_include_directories(rom_decompressor PRIVATE "${sources}/fmt/include" "${sources}/toml11/include"
    "${sources}/elfio")
if(WIN32)
    # The selected Windows RT64 dependency already supplies zlib for x64.
    set(zlib "${TOOIE_DEPS_ROOT}/rt64/src/contrib/mupen64plus-win32-deps/zlib-1.2.13")
    target_include_directories(rom_decompressor PRIVATE "${zlib}/include")
    target_link_libraries(rom_decompressor PRIVATE "${zlib}/lib/x64/zlib.lib")
    configure_file("${zlib}/lib/x64/zlib.dll" "${CMAKE_CURRENT_BINARY_DIR}/zlib.dll" COPYONLY)
else()
    find_package(ZLIB REQUIRED)
    target_link_libraries(rom_decompressor PRIVATE ZLIB::ZLIB)
endif()
