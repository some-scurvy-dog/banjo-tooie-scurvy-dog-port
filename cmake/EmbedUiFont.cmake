# Keep the existing licensed UI font in the executable, independent of cwd.
file(READ "${INPUT}" _font HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _bytes "${_font}")
file(WRITE "${OUTPUT}" "#include <cstddef>\nnamespace tooie::ui {\nextern const unsigned char font_data[] = {${_bytes}};\nextern const std::size_t font_size = sizeof(font_data);\n}\n")
