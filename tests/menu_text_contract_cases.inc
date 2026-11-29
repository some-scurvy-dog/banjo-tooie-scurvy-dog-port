// tests/menu_text_contract_cases.inc
// D20 supplemental text contracts for tests/baseline_menu_render_operation_test.cpp.
//
// This file is included once inside that harness's anonymous namespace, after group6 and before init_layout. Its
// helpers, constants, call(), setup(), traverse() and literal word builders are therefore directly visible. Five
// named groups join main's existing FR0/FR1 loop. Repeating FR0/FR1 is the same coverage, not new scenarios.
//
// Subjects are actual extracted bodies in namespace candidate, addressed only through the generated layout macros:
//   - text1 runs gcnewoption_entrypoint_1 with its complete connected chain. That is the primary and upper-wrap
//     occurrence of one synthetic box, with real FE0->B798C pushes, followed by the actual B7448/B62CC traversal
//     of both lines. It then calls tooie_bk_text_scope/_pushed/_enter/_record/_close/_freed directly.
//   - text2..text5 call the same helpers and tooie_bk_text_draw_glyph(buffers, rectangle) directly.
// Every direct call goes through call(), which applies all of these checks:
//   - sign-extended o32 arguments and FR0/FR1 odd-register mapping;
//   - callee-saved register checks and SP/RA/status checks;
//   - stack canaries;
//   - whole-RAM permitted-write comparison;
//   - lexical restoration and output tails.
// tx_call() also requires that a direct helper made no original boundary call.
//
// Expected data is literal or independent arithmetic:
//   - the published command/matrix words (D19's builders, generalized here without changing their old callers);
//   - correctly rounded IEEE single reciprocals 1.0f/float(2w) and 1.0f/float(2h);
//   - signed 64-bit floor(product/128) endpoints with s16 range predicates.
// Nothing here includes the deleted menu_text.hpp. Nothing re-implements the guest
// Queue/owner/admission/generation/geometry policy, and no expected value is learned from fresh output.
//
// Declared limits:
//   - zoombox entry28/29/38 are typed recording doubles only inside the named upper-wrap case. entry38's original
//     +0x1B0 store and its internal layout helper are not executed, so the wrap line's screen position is NOT tested.
//     The case does test its call arguments, save/restore order, font effect and occurrence page/ID binding.
//   - The relocation case presents the documented state that an external index-preserving vector defrag leaves:
//     row bytes and begin/end moved, index and words kept. It does not execute original B5E3C or allocator internals.
//   - String bounds are outcome/guard checks on mapped 16MiB RAM. There is no highest-address-read trace or sanitizer.
//   - The motion case is an output-data/arithmetic illustration, not RT64, GPU, pixel or interpolation acceptance.
//   - Record-table and construction-byte-cap stress are implementation bounds, not retained obligations. They are
//     not exercised.

// ---- Supplemental constants and explicit synthetic spans -------------------------------------------------------

constexpr uint32_t TX_PAGE0 = 0x30200000u;  // slot0/invocation0/physical0 primary-role text page
constexpr uint32_t TX_PAGE1 = 0x30200100u;  // the same occurrence's upper-wrap-role text page
static_assert(TX_PAGE0 % 256u == 0u && TX_PAGE1 % 256u == 0u && TX_PAGE0 != TX_PAGE1,
              "occurrence text pages are distinct 256-aligned blocks");
constexpr uint32_t TX_LINE_GLYPHS = 128u;  // the second line's page offset inside one occurrence block
constexpr uint32_t TX_PROJECTION_ID = 0x30230000u;
constexpr uint32_t TX_SIMPLE_VERTS = 0x0240AAA9u;
constexpr uint32_t TX_SKIP_ALL = 1u;
constexpr uint32_t TX_OPEN = 160u, TX_GLYPH = 144u, TX_CLOSE = 32u, TX_RECT = 24u;
constexpr uint32_t TX_OWNER_BYTES = 28u;  // index, frame, generation, string, xy, base, cut
constexpr uint32_t TXT_DRAW_CUT = 1828u;
constexpr uint32_t TX_ROW = 0x14u;  // print-buffer element stride
constexpr uint32_t TX_XY = 0x001C0004u;
// Bounded-string inputs in the last 16 bytes of the mapped 16MiB RDRAM. They are validated disjoint from every
// image, synthetic and fixed span.
constexpr uint32_t TX_RAM_END = 0x81000000u;
constexpr uint32_t TX_TAIL_BYTES = 0x10u;
constexpr uint32_t TX_TAIL = TX_RAM_END - TX_TAIL_BYTES;
// Small explicit synthetic spans in the unused tail of the objects region (OBJ + 0x1200 .. OBJ + 0x1500).
// The subjects only read them.
constexpr uint32_t TX_LONG_OFFSET = 0x1200u, TX_LONG_BYTES = 0x100u;    // one string of up to 129 bytes + NUL
constexpr uint32_t TX_SHORT_OFFSET = 0x1300u, TX_SHORT_BYTES = 0x100u;  // sixteen 16-byte short strings
constexpr uint32_t TX_ROWS_OFFSET = 0x1400u, TX_ROWS_BYTES = 0x100u;    // relocated row area
static_assert(TX_LONG_OFFSET + TX_LONG_BYTES == TX_SHORT_OFFSET && TX_SHORT_OFFSET + TX_SHORT_BYTES == TX_ROWS_OFFSET &&
              TX_ROWS_OFFSET + TX_ROWS_BYTES <= OBJ_BYTES, "supplemental spans are contiguous inside the objects region");
static_assert(std::numeric_limits<float>::is_iec559 && std::numeric_limits<float>::digits == 24 &&
              std::numeric_limits<float>::round_style == std::round_to_nearest, "IEC 559 single, round to nearest");
static_assert(FLT_EVAL_METHOD == 0, "float expressions are evaluated in single precision (no excess precision)");

uint32_t tx_long() { return OBJ + TX_LONG_OFFSET; }
uint32_t tx_short(uint32_t k) { return OBJ + TX_SHORT_OFFSET + 0x10u * k; }
uint32_t tx_rows() { return OBJ + TX_ROWS_OFFSET; }
uint32_t tx_row(uint32_t k) { return REC + TX_ROW * k; }

void tx_require_spans(const std::string& what) {
    const std::string w = mode_tag() + " " + what;
    require(OBJ != 0u && REC == VEC + 0x20u, w + ": synthetic layout is not initialized");
    require(STR2 + 0x40u <= tx_long() && tx_rows() + TX_ROWS_BYTES <= OBJ + OBJ_BYTES,
        w + ": supplemental string/row spans leave the unused objects tail");
    require(tx_row(REC_CAP) <= VEC + VEC_BYTES, w + ": controlled rows leave the vector region");
    require(uint64_t(ram_base) + ram_bytes == TX_RAM_END && span_in(TX_TAIL, TX_TAIL_BYTES, ram_base, ram_bytes),
        w + ": tail inputs are not the last mapped RDRAM bytes");
    struct Named {
        const char* name;
        uint32_t begin, bytes;
    };
    const Named others[] = {{"linked image", IMAGE, IMAGE_BYTES}, {"menu", MENU, MENU_BYTES},
        {"scope", SCOPE, SCOPE_BYTES}, {"ui", UI, UI_BYTES}, {"bk", BK, BK_BYTES}, {"text", TEXT, TEXT_BYTES},
        {"float", FLOATS, FLOATS_BYTES}, {"camera", CAMERA, CAMERA_BYTES},
        {"camera main", CAMERA_MAIN, CAMERA_REDIRECTED - CAMERA_MAIN}, {"bridge", BRIDGE, BRIDGE_BYTES},
        {"objects", OBJ, OBJ_BYTES}, {"vector", VEC, VEC_BYTES}, {"matrices", MTX, MTX_BYTES},
        {"stack", STK, STK_REGION}, {"widescreen_enabled", A_WIDESCREEN, 2u}, {"D_8011A620", A_BG_COLOR, 4u},
        {"BKT buffers", A_BUFFERS, 8u}, {"framebuffer size", A_FB_WIDTH, 4u}, {"D_80128180", A_PRINTER, 0x50u},
        {"D_8012D470", A_SPRITE, 0x9Cu}, {"fxdialog section 717 BSS", A_PLACEMENT, 32u}};
    for (const Named& o : others) {
        require(!overlaps(TX_TAIL, TX_TAIL_BYTES, o.begin, o.bytes), w + ": tail string inputs overlap " + o.name);
    }
}

void tx_int(int64_t got, int64_t want, const std::string& what) {
    require(got == want, mode_tag() + " " + what + ": got " + std::to_string(got) + ", expected " + std::to_string(want));
}

int32_t tx_hi(uint32_t w) { return int32_t(int16_t(uint16_t(w >> 16))); }
int32_t tx_lo(uint32_t w) { return int32_t(int16_t(uint16_t(w & 0xFFFFu))); }

// ---- Independent expectations ----------------------------------------------------------------------------------

void tx_require_nearest(const std::string& what) {
    require(std::fegetround() == FE_TONEAREST, mode_tag() + " " + what + ": host rounding is not round-to-nearest");
}

// Bits of the correctly rounded IEEE single quotient 1.0f/float(divisor). The divisor is exact below 2^24, and this is
// one division in nearest mode. This is not the guest's integer bkt_reciprocal.
uint32_t tx_reciprocal_bits(uint32_t divisor) {
    require(divisor >= 2u && divisor <= 4096u, "reciprocal divisor outside 2..4096");
    volatile float exact = float(divisor);
    volatile float quotient = 1.0f / exact;
    return fw(quotient);
}

// D19 open_words() generalized to any framebuffer size. Literal command/matrix fields; reciprocals from IEEE division.
std::vector<uint32_t> open_words_sized(uint32_t at, uint32_t width, uint32_t height) {
    const uint32_t scale = ((2u * width) << 16) | (2u * height);
    return {0xDE010000u, at + 88u, scale, 0x01FF0000u, scale, 0x01FF0000u,
        tx_reciprocal_bits(2u * width), 0u, 0u, 0u, 0u, tx_reciprocal_bits(2u * height), 0u, 0u, 0u, 0u,
        0x3F800000u, 0u, 0u, 0u, 0u, 0x3F800000u,
        0x64000015u, 0u, 0xDC080008u, at + 8u, 0x6400001Du, 0u, 0x6400000Cu, TX_PROJECTION_ID, 0x00200003u, 0u,
        0x64000030u, 7u, 0u, at + 24u, 0x64000029u, 0u, 0xD9F0F9FEu, 0x00200004u};
}

// D19 glyph_words() generalized to an explicit group ID.
std::vector<uint32_t> glyph_packet(uint32_t at, uint32_t id, uint32_t flags, const std::array<uint32_t, 4>& xy,
                                   const std::array<uint32_t, 4>& st) {
    std::vector<uint32_t> w = {0xDE010000u, at + 72u};
    for (uint32_t k = 0u; k < 4u; ++k) w.insert(w.end(), {xy[k], 0u, st[k], 0xFFFFFFFFu});
    w.insert(w.end(), {0xDA380002u, FLOATS, 0x6400000Cu, id, flags, 0u, 0xE3000C00u, 0x00080000u, 0x01004008u, at + 8u,
        0x07000206u, 0x00000604u, 0xE3000C00u, 0u, 0x6400000Du, 1u, 0xD8380002u, 64u});
    return w;
}

// One controlled original texture rectangle: G_TEXRECT corners (10.2), RDPHALF_1 s/t (S10.5), RDPHALF_2 steps (S5.10).
struct TxRect {
    uint32_t tile;
    int32_t ulx, uly, lrx, lry, s, t, dsdx, dtdy;
};

std::array<uint32_t, 6> tx_rect_words(const TxRect& r) {
    const auto u12 = [](int32_t v) { return uint32_t(v) & 0xFFFu; };
    const auto u16 = [](int32_t v) { return uint32_t(uint16_t(v)); };
    return {0xE4000000u | (u12(r.lrx) << 12) | u12(r.lry), ((r.tile & 7u) << 24) | (u12(r.ulx) << 12) | u12(r.uly),
        0xE1000000u, (u16(r.s) << 16) | u16(r.t), 0xF1000000u, (u16(r.dsdx) << 16) | u16(r.dtdy)};
}

// Expected quad endpoints use signed 64-bit products and mathematical floor(product / 128), with no signed shift.
struct TxQuad {
    bool ok = false;
    int64_t x[2] = {}, y[2] = {}, s[2] = {}, t[2] = {};
    std::array<uint32_t, 4> xy{}, st{};
};

int64_t tx_floor128(int64_t value) {
    const int64_t quotient = value / 128;  // truncates toward zero
    return (value % 128 != 0 && value < 0) ? quotient - 1 : quotient;
}

bool tx_s16(int64_t v) { return v >= -32768 && v <= 32767; }
uint32_t tx_u16(int64_t v) { return uint32_t(uint64_t(v) & 0xFFFFu); }

TxQuad tx_expect_quad(const TxRect& r, int64_t width, int64_t height) {
    TxQuad q;
    q.x[0] = int64_t(r.ulx) - 2 * width;
    q.x[1] = int64_t(r.lrx) - 2 * width;
    q.y[0] = 2 * height - int64_t(r.uly);
    q.y[1] = 2 * height - int64_t(r.lry);
    q.s[0] = 2 * int64_t(r.s);
    q.s[1] = 2 * (int64_t(r.s) + tx_floor128((int64_t(r.lrx) - int64_t(r.ulx)) * int64_t(r.dsdx)));
    q.t[0] = 2 * int64_t(r.t);
    q.t[1] = 2 * (int64_t(r.t) + tx_floor128((int64_t(r.lry) - int64_t(r.uly)) * int64_t(r.dtdy)));
    q.ok = true;
    for (uint32_t k = 0u; k < 2u; ++k) {
        q.ok = q.ok && tx_s16(q.x[k]) && tx_s16(q.y[k]) && tx_s16(q.s[k]) && tx_s16(q.t[k]);
    }
    for (uint32_t k = 0u; k < 4u; ++k) {
        const uint32_t column = k & 1u, row = k >> 1;
        q.xy[k] = (tx_u16(q.x[column]) << 16) | tx_u16(q.y[row]);
        q.st[k] = (tx_u16(q.s[column]) << 16) | tx_u16(q.t[row]);
    }
    return q;
}

// Anchors that tie the generalized builders and independent arithmetic to D19's accepted literal data.
void tx_require_builders(const std::string& what) {
    tx_require_nearest(what);
    eq(tx_reciprocal_bits(640u), 0x3ACCCCCDu, what + " IEEE 1/640 equals D19's literal open word 6");
    eq(tx_reciprocal_bits(480u), 0x3B088889u, what + " IEEE 1/480 equals D19's literal open word 11");
    require(open_words_sized(OUT, 320u, 240u) == open_words(OUT), what + ": sized open builder differs from D19's literal");
    require(glyph_packet(OUT, TX_PAGE0, 1u, XY_NORMAL, ST_NORMAL) == glyph_words(OUT, 1u, XY_NORMAL, ST_NORMAL),
        what + ": generalized glyph builder differs from D19's literal");
    const TxRect d19{0u, 96, 0, 128, 32, 0, 0, 0x400, 0x400};
    require(tx_rect_words(d19) == RECT_NORMAL, what + ": rectangle words differ from D19's RECT_NORMAL");
    const TxQuad q = tx_expect_quad(d19, 320, 240);
    require(q.ok && q.xy == XY_NORMAL && q.st == ST_NORMAL, what + ": quad arithmetic differs from D19's literal quad");
}

// ---- Bounded independent command reader (emitted words only) ---------------------------------------------------

struct CommandReader {
    int viewport = 0, projection = 0, projection_groups = 0, geometry = 0, modelview = 0, glyph_groups = 0;
    bool perspective = false;
    uint32_t perspective_on = 0u, textures = 0u, branches = 0u, vertex_loads = 0u, noops = 0u, original_words = 0u;
    std::vector<uint32_t> glyph_ids, glyph_flags, projection_ids;
    std::vector<Range> data;  // inline data skipped by G_DL branches
};

bool tx_in_data(const CommandReader& r, uint32_t at, uint32_t bytes) {
    for (const Range& d : r.data) {
        if (span_in(at, bytes, d.begin, d.bytes)) return true;
    }
    return false;
}

// The reader inspects one emitted span. It checks branch and vertex/matrix/viewport target bounds and requires
// positive progress. It tracks every state stack the words touch. It never generates or decodes the subject's policy.
void read_commands(uint32_t begin, uint32_t end, CommandReader& r, const std::string& what) {
    const std::string w = mode_tag() + " " + what + " command reader";
    require(begin % 8u == 0u && end % 8u == 0u && begin <= end && end - begin <= OUT_HALF, w + ": span");
    const uint32_t limit = (end - begin) / 8u;
    uint32_t steps = 0u;
    uint32_t at = begin;
    while (at < end) {
        require(++steps <= limit, w + ": no positive progress at " + hex(at));
        const uint32_t w0 = word(at), w1 = word(at + 4u);
        const std::string here = w + " at " + hex(at);
        uint32_t next = at + 8u;
        if (w0 == 0xDE010000u) {
            require(w1 > at + 8u && w1 <= end && w1 % 8u == 0u, here + ": branch target " + hex(w1) + " outside the span");
            r.data.push_back({at + 8u, w1 - (at + 8u)});
            ++r.branches;
            next = w1;
        } else if (w0 == 0x64000015u) {
            ++r.viewport;
        } else if (w0 == 0x64000016u) {
            require(--r.viewport >= 0, here + ": viewport pop underflow");
        } else if (w0 == 0xDC080008u) {
            require(tx_in_data(r, w1, 16u), here + ": viewport is not branched-over inline data");
        } else if (w0 == 0x6400001Du) {
            ++r.projection;
        } else if (w0 == 0x6400001Eu) {
            require(--r.projection >= 0, here + ": projection pop underflow");
        } else if (w0 == 0x64000029u) {
            ++r.geometry;
        } else if (w0 == 0x6400002Au) {
            require(--r.geometry >= 0, here + ": geometry pop underflow");
        } else if (w0 == 0xD9F0F9FEu) {
            require(w1 == 0x00200004u, here + ": geometry mode word");
        } else if (w0 == 0x6400000Cu) {
            require(at + 16u <= end && word(at + 12u) == 0u, here + ": group push shape");
            const uint32_t flags = word(at + 8u);
            if (flags & 2u) {
                ++r.projection_groups;
                r.projection_ids.push_back(w1);
            } else {
                ++r.glyph_groups;
                r.glyph_ids.push_back(w1);
                r.glyph_flags.push_back(flags);
            }
            next = at + 16u;
        } else if (w0 == 0x6400000Du) {
            if (w1 & 0x100u) {
                require(--r.projection_groups >= 0, here + ": projection group pop underflow");
            } else {
                require(--r.glyph_groups >= 0, here + ": glyph group pop underflow");
            }
        } else if (w0 == 0x64000030u) {
            require(at + 16u <= end && w1 == 7u && word(at + 8u) == 0u && tx_in_data(r, word(at + 12u), 64u),
                here + ": matrix reference is not branched-over inline data");
            next = at + 16u;
        } else if (w0 == 0xDA380002u) {
            require(w1 == FLOATS, here + ": modelview load is not the identity FLOATS pointer");
            ++r.modelview;
        } else if (w0 == 0xD8380002u) {
            require(w1 == 64u && --r.modelview >= 0, here + ": modelview pop");
        } else if (w0 == 0xE3000C00u) {
            require(w1 == 0u || w1 == 0x00080000u, here + ": texture perspective word");
            r.perspective = w1 == 0x00080000u;
            if (r.perspective) ++r.perspective_on;
        } else if (w0 == 0x01004008u) {
            require(w1 < at && tx_in_data(r, w1, 64u), here + ": vertices are not branched-over inline data");
            ++r.vertex_loads;
        } else if (w0 == 0x07000206u) {
            require(w1 == 0x00000604u, here + ": quad triangles");
        } else if ((w0 >> 24) == 0xD7u) {
            ++r.textures;
        } else if (w0 == 0u && w1 == 0u) {
            ++r.noops;
        } else if ((w0 >> 24) == 0xE4u || w0 == 0xE1000000u || w0 == 0xF1000000u) {
            ++r.original_words;
        } else {
            fail(here + ": unknown command " + hex(w0));
        }
        at = next;
    }
    require(at == end, w + ": did not end exactly at the emitted cursor");
    require(r.viewport == 0 && r.projection == 0 && r.projection_groups == 0 && r.geometry == 0 && r.modelview == 0 &&
        r.glyph_groups == 0 && !r.perspective, w + ": unbalanced state stack or texture perspective left on");
}

// ---- Direct actual text helper calls ---------------------------------------------------------------------------

uint32_t tx_call(GuestFunction function, const char* name, std::initializer_list<uint32_t> arguments,
                 const std::string& what) {
    fx.calls.clear();
    const uint32_t result = call(function, what + " " + name, arguments);
    require(fx.calls.empty(), mode_tag() + " " + what + ": " + name + " made an original boundary call");
    return result;
}

uint32_t tx_scope(uint32_t opening, uint32_t base, uint32_t cut, const std::string& what) {
    return tx_call(candidate::tooie_bk_text_scope, "tooie_bk_text_scope", {opening, base, cut}, what);
}

uint32_t tx_pushed(uint32_t record, const std::string& what) {
    return tx_call(candidate::tooie_bk_text_pushed, "tooie_bk_text_pushed", {record}, what);
}

void tx_enter(uint32_t buffers, const std::string& what) {
    (void)tx_call(candidate::tooie_bk_text_enter, "tooie_bk_text_enter", {buffers}, what);
}

uint32_t tx_record(uint32_t record, const std::string& what) {
    return tx_call(candidate::tooie_bk_text_record, "tooie_bk_text_record", {record}, what);
}

uint32_t tx_glyph(uint32_t buffers, uint32_t rectangle, const std::string& what) {
    return tx_call(candidate::tooie_bk_text_draw_glyph, "tooie_bk_text_draw_glyph", {buffers, rectangle}, what);
}

void tx_close(uint32_t leave, const std::string& what) {
    (void)tx_call(candidate::tooie_bk_text_close, "tooie_bk_text_close", {leave}, what);
}

void tx_freed(const std::string& what) {
    (void)tx_call(candidate::tooie_bk_text_freed, "tooie_bk_text_freed", {}, what);
}

// ---- Controlled inputs (test-written between calls; the subjects only read them) -------------------------------

void tx_vector(uint32_t begin, uint32_t rows) {
    put(A_PRINTER, VEC);  // D_80128180.entries
    put(VEC, TX_ROW);
    put(VEC + 4u, begin);
    put(VEC + 8u, begin + TX_ROW * rows);
    put(VEC + 12u, REC_CAP);
}

void tx_put_row(uint32_t row, uint32_t xy, uint32_t string) {
    put(row, xy);
    put(row + 0xCu, string);
}

void tx_put_string(uint32_t at, const std::string& text, bool terminate) {
    const uint32_t bytes = uint32_t(text.size()) + (terminate ? 1u : 0u);
    require(bytes != 0u && span_in(at, bytes, ram_base, ram_bytes), "string input outside mapped RDRAM at " + hex(at));
    for (uint32_t i = 0u; i < text.size(); ++i) put_byte(at + i, uint8_t(text[i]));
    if (terminate) put_byte(at + uint32_t(text.size()), 0u);
}

void tx_next_construction() { put(BK + BK_FRAMES, word(BK + BK_FRAMES) + 1u); }

// The used prefix of the main output half regains its canary and the real cursor returns to OUT.
void tx_reset_output(const std::string& what) {
    const uint32_t cursor = word(A_BUFFERS);
    require(cursor >= OUT && cursor <= OUT + OUT_HALF, mode_tag() + " " + what + ": cursor outside the main half");
    for (uint32_t a = OUT; a < cursor; ++a) put_byte(a, 0xC5u);
    put(A_BUFFERS, OUT);
}

// Observation of the actual owner table: the entry whose index word is `index` among the live entries.
uint32_t tx_owner_slot(uint32_t index, const std::string& what) {
    const uint32_t count = word(TEXT + TXT_COUNT);
    require(count <= 64u, mode_tag() + " " + what + ": owner count " + std::to_string(count));
    for (uint32_t k = 0u; k < count; ++k) {
        if (word(TEXT + TXT_OWNERS + TX_OWNER_BYTES * k) == index) return k;
    }
    fail(mode_tag() + " " + what + ": no owner-table entry for index " + std::to_string(index));
}

void tx_expect_owner(uint32_t k, const std::vector<uint32_t>& want, const std::string& what) {
    expect_words(TEXT + TXT_OWNERS + TX_OWNER_BYTES * k, want, what + " owner entry");
}

void tx_expect_draw(uint32_t open, uint32_t base, uint32_t cut, uint32_t glyph, uint32_t left, const std::string& what) {
    eq(word(TEXT + TXT_DRAW_OPEN), open, what + " draw_open");
    eq(word(TEXT + TXT_DRAW_BASE), base, what + " draw_base");
    eq(word(TEXT + TXT_DRAW_CUT), cut, what + " draw_cut");
    eq(word(TEXT + TXT_DRAW_GLYPH), glyph, what + " draw_glyph");
    eq(word(TEXT + TXT_LEFT), left, what + " left");
}

// One owned record (row 0, page TX_PAGE0) admitted by the actual helpers in a fresh construction. The actual sequence
// is scope open, push, scope close, enter and record. Returns the cursor at its open bracket.
uint32_t tx_admit(uint32_t width, uint32_t height, uint32_t string, uint32_t cut, const std::string& what) {
    tx_next_construction();
    put_half(A_FB_WIDTH, uint16_t(width));
    put_half(A_FB_HEIGHT, uint16_t(height));
    tx_vector(REC, 1u);
    tx_put_row(REC, TX_XY, string);
    eq(tx_scope(1u, TX_PAGE0, cut, what), 1u, what + " scope opens for the occurrence page");
    eq(tx_pushed(REC, what), 1u, what + " scoped push owns row 0");
    eq(tx_scope(0u, 0u, 0u, what), 0u, what + " scope closes");
    tx_enter(A_BUFFERS, what);
    const uint32_t cursor = word(A_BUFFERS);
    eq(tx_record(REC, what), 2u, what + " owned record admitted");
    return cursor;
}

// ---- Contract 1: occurrence binding and ownership --------------------------------------------------------------

std::vector<std::string> tx_wrap_chain_names() {
    std::vector<std::string> s = chain_names(true, 1);
    s.insert(s.end(), {"_gczoombox_entrypoint_29", "_gczoombox_entrypoint_28", "_gczoombox_entrypoint_38"});
    const std::vector<std::string> occurrence = chain_names(false, 1);
    require(!occurrence.empty() && occurrence.front() == "func_80800000_gcnewoption", "wrap chain template drift");
    s.insert(s.end(), occurrence.begin() + 1, occurrence.end());
    s.insert(s.end(), {"_gczoombox_entrypoint_38", "_gczoombox_entrypoint_28"});
    return s;
}

std::vector<std::string> tx_two_record_text_names() {
    std::vector<std::string> s = {"vector_size", "func_800E79E8", "func_800E7988", "vector_begin", "vector_end"};
    for (int k = 0; k < 2; ++k) {
        s.insert(s.end(), {"func_800D3724", "func_800B71F4", "func_800B7174", "func_800B5FE4", "func_800E7828",
            "func_800B5C10", "func_800E7694"});
    }
    s.insert(s.end(), {"func_800E7A4C", "vector_clear", "func_800B7A98"});
    return s;
}

template <typename Function>
void tx_expect_inactive(const char* name, Function function, const std::string& what) {
    recomp_context probe{};
    configure_float_mode(probe);
    bool threw = false;
    try {
        function(ram.data(), &probe);
    } catch (const std::runtime_error& error) {
        threw = std::string(error.what()).find(name) != std::string::npos;
    }
    require(threw, mode_tag() + " " + what + ": " + name + " did not fail with its name outside the named case");
}

void tx_occurrence_pages(const std::string& g) {
    Setup s;
    setup(s);
    // The original upper-wrap condition is a real input: count 1, spacing 10, item_y[0] 0 < spacing, wrap_font 3,
    // base_y 0. write_objects seeded count, spacing, base_y and the box's s16 +0x1BC font 8.
    put_float(OPTION + 0x080u, 0.0f);
    put_half(OPTION + 0x034u, 3u);
    eq(half(OPTION + 0x002u), 1u, g + " count");
    eq(word(OPTION + 0x014u), fw(10.0f), g + " spacing");
    eq(half(OPTION + 0x256u), 0u, g + " base_y");
    eq(half(BOX + 0x1BCu), 8u, g + " seeded box font");
    const uint32_t raw = word(BK + BK_FRAMES), generation = word(TEXT + TXT_GENERATION);
    const uint32_t groups0 = word(BK + BK_GROUPS);

    const std::string a = g + " upper-wrap option draw";
    fx.wrap_services = true;
    run_option(a);
    fx.wrap_services = false;
    // The full caller restores its lexical state; call() has checked that. The caller's final entry28 restores
    // +0x1BC, so no permitted span is added. Any unrestored write fails the existing whole-RAM comparison.
    expect_names(tx_wrap_chain_names(), a);
    expect_args("_gczoombox_entrypoint_29", 0u, {BOX, 8u}, a + " saves the seeded font");
    expect_args("_gczoombox_entrypoint_28", 0u, {BOX, 3u}, a + " sets wrap_font 3");
    expect_args("_gczoombox_entrypoint_38", 0u, {BOX, 10u}, a + " sets Y item_y + spacing * count + base_y");
    expect_args("_gczoombox_entrypoint_38", 1u, {BOX, 0u}, a + " restores Y base_y + saved_y");
    expect_args("_gczoombox_entrypoint_28", 1u, {BOX, 8u}, a + " restores the old font");
    eq(half(BOX + 0x1BCu), 8u, a + " box +0x1BC restored");
    expect_args("vector_new", 0u, {0x14u, 8u}, a);
    expect_args("vector_push_back", 0u, {A_PRINTER}, a + " primary real FE0->B798C push");
    expect_args("vector_push_back", 1u, {A_PRINTER}, a + " upper-wrap real FE0->B798C push");
    expect_args("func_80800E44_gczoombox", 1u, {BOX, BOX + 0x60u, BOX}, a + " wrap line formatted");
    expect_args("func_800B7ADC", 0u, {8u}, a + " primary text font");
    expect_args("func_800B7ADC", 1u, {3u}, a + " wrap text font from entry28");
    expect_args("func_800DF410", 0u, {8u}, a + " primary model font");
    expect_args("func_800DF410", 1u, {3u}, a + " wrap model font");
    expect_args("func_800E257C", 0u, {8u}, a + " primary sprite alpha 8 * 255 / 255");
    expect_args("func_800E257C", 1u, {2u}, a + " wrap sprite alpha 3 * 239 / 255");
    expect_args("mlMtxApply", 1u, {MTX + 64u}, a + " wrap matrix");
    expect_args("func_800E2180", 1u, {A_BUFFERS, IMG_A, 0u}, a + " wrap sprite draw");

    require(fx.de.size() == 2u, mode_tag() + " " + a + ": primary and upper-wrap model DE498 expected");
    expect_menu_model(fx.de[0], 1u, a + " primary");
    const DeObs& wrap = fx.de[1];
    eq(wrap.kind, 4u, a + " wrap DE498 owner kind MENU");
    eq(wrap.id, 0x30000200u, a + " wrap model id (role 1, component 0)");
    eq(wrap.cur, 0x30000200u, a + " wrap current transform id");
    eq(wrap.skip, 1u, a + " wrap cut");
    eq(wrap.pending, 0u, a + " wrap own_draw_pending");
    eq(wrap.gated, 1u, a + " wrap model_gated");
    eq(wrap.ui_active, 0u, a + " wrap UI inactive");
    eq(wrap.scope_depth, 1u, a + " wrap scope depth");
    eq(wrap.model, MODEL9F1, a + " wrap model");
    expect_sprite(OUT, MTX, IMG_A, true, 1u, a + " primary");
    expect_words(OUT + 48u, {0xDA380002u, MTX + 64u, 0x6400000Cu, 0x30000300u, 1u, 0u, 0xDE000000u, IMG_A, 0xD8380002u,
        0x40u, 0x6400000Du, 1u}, a + " upper-wrap owned sprite (role 1, component 1)");
    for (uint32_t k = 0u; k < 16u; ++k) eq(word(MTX + 64u + 4u * k), MATRIX_WORD + k, a + " wrap applied matrix");
    eq(word(A_BUFFERS), OUT + 96u, a + " two owned sprites");
    eq(word(A_BUFFERS + 4u), MTX + 128u, a + " two matrices");
    eq(word(BK + BK_GROUPS), groups0 + 2u, a + " two real sprite groups");
    expect_slot(11u, 1u, 1u, 1u, a);
    eq(half(BOX + 0x1ACu), 223u, a + " box alpha after both occurrences");

    eq(word(TEXT + TXT_COUNT), 2u, a + " two owned lines");
    expect_words(TEXT + TXT_PENDING_BASE, {0u, 0u, 0u}, a + " text scope closed");
    // Both rows carry the same x/y only because entry38's layout helper is not executed. No wrap position is claimed.
    tx_expect_owner(0u, {0u, raw, generation, BOX + 0x60u, TX_XY, TX_PAGE0, 1u}, a + " primary line page");
    tx_expect_owner(1u, {1u, raw, generation, BOX + 0x60u, TX_XY, TX_PAGE1, 1u}, a + " upper-wrap line page");
    eq(uint32_t(half(tx_row(0u) + 6u)) >> 12, 8u, a + " primary record font");
    eq(uint32_t(half(tx_row(1u) + 6u)) >> 12, 3u, a + " wrap record font");
    eq(word(tx_row(1u) + 0xCu), BOX + 0x60u, a + " wrap record string");

    const std::string t = g + " upper-wrap traversal";
    const uint32_t c = word(A_BUFFERS);
    traverse(A_BUFFERS, t);
    expect_names(tx_two_record_text_names(), t);
    expect_words(c, open_words(c), t + " primary open");
    expect_words(c + 160u, texture_words(), t + " primary texture");
    expect_words(c + 216u, {0u, 0u, 0u, 0u, 0u, 0u}, t + " primary rectangle retired");
    expect_words(c + 240u, glyph_packet(c + 240u, TX_PAGE0, TX_SKIP_ALL, XY_NORMAL, ST_NORMAL), t + " primary glyph page");
    expect_words(c + 384u, close_words(), t + " primary close at the next record");
    expect_words(c + 416u, open_words(c + 416u), t + " upper-wrap open");
    expect_words(c + 576u, texture_words(), t + " upper-wrap texture");
    expect_words(c + 632u, {0u, 0u, 0u, 0u, 0u, 0u}, t + " upper-wrap rectangle retired");
    expect_words(c + 656u, glyph_packet(c + 656u, TX_PAGE1, TX_SKIP_ALL, XY_NORMAL, ST_NORMAL), t + " upper-wrap glyph page");
    expect_words(c + 800u, close_words(), t + " final close");
    eq(word(A_BUFFERS), c + 832u, t + " cursor after both lines");
    eq(fx.rect_captures, 2u, t + " published rectangle observations");
    eq(fx.rect_addr, c + 632u, t + " last published rectangle address");
    for (uint32_t k = 0u; k < 6u; ++k) eq(fx.rect[k], RECT_NORMAL[k], t + " published original rectangle word");
    eq(word(TEXT + TXT_SPENT), 672u, t + " two one-glyph charges");
    expect_text_exit(t);
    expect_args("func_800E79E8", 0u, {A_BUFFERS, c}, t);
    expect_args("func_800D3724", 0u, {8u}, t + " primary record font");
    expect_args("func_800D3724", 1u, {3u}, t + " wrap record font");
    expect_args("func_800B71F4", 1u, {A_BUFFERS, tx_row(1u)}, t);
    expect_args("func_800B7174", 1u, {tx_row(1u)}, t);
    expect_args("func_800B5C10", 1u, {3u, 0u}, t + " wrap glyph font");
    expect_args("func_800E7A4C", 0u, {A_BUFFERS, c + 832u}, t);
    expect_args("vector_clear", 0u, {VEC, c + 832u, 0u}, t + " vector_clear after close");

    tx_expect_inactive("_gczoombox_entrypoint_28", _gczoombox_entrypoint_28, g);
    tx_expect_inactive("_gczoombox_entrypoint_29", _gczoombox_entrypoint_29, g);
    tx_expect_inactive("_gczoombox_entrypoint_38", _gczoombox_entrypoint_38, g);
}

void tx_direct_ownership(const std::string& g) {
    Setup s;
    setup(s);
    tx_require_spans(g);
    const uint32_t raw = word(BK + BK_FRAMES), generation = word(TEXT + TXT_GENERATION);
    const uint32_t xy[5] = {0x00100020u, 0x00300040u, 0x00300050u, 0x00300060u, 0x00700070u};
    for (uint32_t k = 0u; k < 5u; ++k) tx_put_string(tx_short(k), std::string(1u, char('A' + k)), true);
    tx_vector(REC, 4u);
    for (uint32_t k = 0u; k < 4u; ++k) tx_put_row(tx_row(k), xy[k], tx_short(k));

    const std::string p = g + " pushes";
    eq(tx_pushed(tx_row(0u), p), 0u, p + " outside any text scope: unowned");
    eq(word(TEXT + TXT_COUNT), 0u, p + " no owner outside the scope");
    eq(tx_scope(1u, TX_PAGE0, 0u, p), 1u, p + " scope opens");
    expect_words(TEXT + TXT_PENDING_BASE, {TX_PAGE0, 0u, 0u}, p + " pending page/cut/lines");
    eq(tx_pushed(tx_row(1u), p), 1u, p + " first line owned");
    eq(tx_pushed(tx_row(2u), p), 1u, p + " second line owned");
    eq(tx_pushed(tx_row(3u), p), 0u, p + " third line unowned");
    expect_words(TEXT + TXT_PENDING_BASE, {TX_PAGE0, 0u, 2u}, p + " two lines consumed");
    eq(tx_scope(0u, 0u, 0u, p), 0u, p + " scope closes");
    expect_words(TEXT + TXT_PENDING_BASE, {0u, 0u, 0u}, p + " scope cleared");
    eq(word(TEXT + TXT_COUNT), 2u, p + " two owners");
    tx_expect_owner(0u, {1u, raw, generation, tx_short(1u), xy[1], TX_PAGE0, 0u}, p + " line 1 owns base");
    tx_expect_owner(1u, {2u, raw, generation, tx_short(2u), xy[2], TX_PAGE0 + TX_LINE_GLYPHS, 0u},
        p + " line 2 owns base+128");

    const std::string q = g + " same-index re-push";
    eq(tx_scope(1u, TX_PAGE1, 1u, q), 1u, q + " scope opens");
    tx_put_row(tx_row(1u), xy[4], tx_short(4u));
    eq(tx_pushed(tx_row(1u), q), 1u, q + " owned");
    eq(tx_scope(0u, 0u, 0u, q), 0u, q + " scope closes");
    eq(word(TEXT + TXT_COUNT), 2u, q + " one owner per index");
    tx_expect_owner(tx_owner_slot(1u, q), {1u, raw, generation, tx_short(4u), xy[4], TX_PAGE1, 1u},
        q + " replaced string/xy/base/cut");
    tx_expect_owner(tx_owner_slot(2u, q), {2u, raw, generation, tx_short(2u), xy[2], TX_PAGE0 + TX_LINE_GLYPHS, 0u},
        q + " other line unchanged");

    const std::string t = g + " traversal";
    tx_enter(A_BUFFERS, t);
    eq(word(TEXT + TXT_BUFFERS), A_BUFFERS, t + " main buffers admitted");
    const uint32_t c = word(A_BUFFERS);
    eq(tx_record(tx_row(0u), t), 0u, t + " row pushed outside the scope is unowned");
    eq(word(A_BUFFERS), c, t + " an unowned record emits nothing");
    tx_put_row(tx_row(1u), xy[1], tx_short(1u));
    eq(tx_record(tx_row(1u), t), 0u, t + " replaced owner's old words refuse");
    eq(word(A_BUFFERS), c, t + " old words emit nothing");
    tx_put_row(tx_row(1u), xy[4], tx_short(4u));
    eq(tx_record(tx_row(1u), t), 2u, t + " replacement words admit");
    tx_expect_draw(1u, TX_PAGE1, 1u, 0u, TX_GLYPH, t + " replacement page and cut");
    expect_words(c, open_words(c), t + " replacement open");
    eq(tx_record(tx_row(2u), t), 2u, t + " second line admits");
    expect_words(c + TX_OPEN, close_words(), t + " the next record closes the previous bracket");
    tx_expect_draw(1u, TX_PAGE0 + TX_LINE_GLYPHS, 0u, 0u, TX_GLYPH, t + " second line page");
    expect_words(c + TX_OPEN + TX_CLOSE, open_words(c + TX_OPEN + TX_CLOSE), t + " second line open");
    eq(tx_record(tx_row(3u), t), 0u, t + " third line stays unowned");
    const uint32_t end = c + 2u * (TX_OPEN + TX_CLOSE);
    expect_words(end - TX_CLOSE, close_words(), t + " second bracket closed");
    eq(word(A_BUFFERS), end, t + " cursor");
    tx_expect_draw(0u, 0u, 0u, 0u, 0u, t + " no bracket for the unowned third line");
    eq(word(TEXT + TXT_SPENT), 2u * 336u, t + " two admitted one-glyph records");
    tx_close(0u, t);
    eq(word(A_BUFFERS), end, t + " close(0) with no open bracket writes nothing");
    tx_close(1u, t);
    eq(word(TEXT + TXT_COUNT), 0u, t + " close(1) consumes ownership");
    eq(word(TEXT + TXT_BUFFERS), 0u, t + " close(1) clears traversal buffers");

    const std::string u = g + " after close(1)";
    tx_enter(A_BUFFERS, u);
    eq(tx_record(tx_row(1u), u), 0u, u + " consumed replacement owner refuses");
    eq(tx_record(tx_row(2u), u), 0u, u + " consumed second-line owner refuses");
    eq(word(A_BUFFERS), end, u + " no output");
    tx_close(1u, u);

    const std::string k = g + " another construction";
    setup(s);
    tx_put_string(tx_short(0u), "A", true);
    tx_vector(REC, 1u);
    tx_put_row(tx_row(0u), xy[0], tx_short(0u));
    eq(tx_scope(1u, TX_PAGE0, 0u, k), 1u, k + " scope opens");
    eq(tx_pushed(tx_row(0u), k), 1u, k + " owned in the first construction");
    eq(tx_scope(0u, 0u, 0u, k), 0u, k + " scope closes");
    tx_next_construction();
    tx_enter(A_BUFFERS, k);
    eq(tx_record(tx_row(0u), k), 0u, k + " stale owner from the previous construction refuses");
    eq(word(A_BUFFERS), OUT, k + " no output");
    tx_close(1u, k);

    const std::string f = g + " free";
    setup(s);
    tx_put_string(tx_short(0u), "A", true);
    tx_vector(REC, 1u);
    tx_put_row(tx_row(0u), xy[0], tx_short(0u));
    eq(tx_scope(1u, TX_PAGE0, 0u, f), 1u, f + " scope opens");
    eq(tx_pushed(tx_row(0u), f), 1u, f + " owned before free");
    eq(tx_scope(0u, 0u, 0u, f), 0u, f + " scope closes");
    const uint32_t generation0 = word(TEXT + TXT_GENERATION);
    tx_freed(f);
    eq(word(TEXT + TXT_GENERATION), generation0 + 1u, f + " generation advances");
    eq(word(TEXT + TXT_COUNT), 0u, f + " owners forgotten");
    tx_enter(A_BUFFERS, f);
    eq(tx_record(tx_row(0u), f), 0u, f + " same index/string/xy after free is unowned");
    eq(word(A_BUFFERS), OUT, f + " no output");
    tx_close(1u, f);
    eq(tx_scope(1u, TX_PAGE1, 0u, f), 1u, f + " new scope opens");
    eq(tx_pushed(tx_row(0u), f), 1u, f + " new scoped push owns again");
    eq(tx_scope(0u, 0u, 0u, f), 0u, f + " new scope closes");
    tx_expect_owner(0u, {0u, raw, generation0 + 1u, tx_short(0u), xy[0], TX_PAGE1, 0u}, f + " new-generation owner");
    tx_enter(A_BUFFERS, f);
    eq(tx_record(tx_row(0u), f), 2u, f + " new owner admits");
    tx_expect_draw(1u, TX_PAGE1, 0u, 0u, TX_GLYPH, f + " new page");
    tx_close(0u, f);
    expect_words(OUT + TX_OPEN, close_words(), f + " prepaid close");
    eq(word(A_BUFFERS), OUT + TX_OPEN + TX_CLOSE, f + " one close");
    tx_close(1u, f);

    // Index-preserving relocation: the documented state an external vector defrag presents. The row bytes and
    // begin/end move while index and words stay the same. Original B5E3C/allocator internals are not executed.
    const std::string r = g + " index-preserving relocation";
    setup(s);
    tx_put_string(tx_short(0u), "A", true);
    tx_put_string(tx_short(1u), "B", true);
    tx_vector(REC, 2u);
    tx_put_row(tx_row(0u), xy[0], tx_short(0u));
    tx_put_row(tx_row(1u), xy[1], tx_short(1u));
    eq(tx_scope(1u, TX_PAGE0, 0u, r), 1u, r + " scope opens");
    eq(tx_pushed(tx_row(1u), r), 1u, r + " index 1 owned");
    eq(tx_scope(0u, 0u, 0u, r), 0u, r + " scope closes");
    for (uint32_t b = 0u; b < 2u * TX_ROW; ++b) put_byte(tx_rows() + b, byte(REC + b));
    put(VEC + 4u, tx_rows());
    put(VEC + 8u, tx_rows() + 2u * TX_ROW);
    tx_expect_owner(0u, {1u, raw, generation, tx_short(1u), xy[1], TX_PAGE0, 0u}, r + " owner unchanged by relocation");
    tx_enter(A_BUFFERS, r);
    eq(tx_record(tx_row(1u), r), 0u, r + " old row address is no longer a live element");
    eq(word(A_BUFFERS), OUT, r + " old address emits nothing");
    eq(tx_record(tx_rows() + TX_ROW, r), 2u, r + " relocated row with retained index and words admits without a push");
    tx_expect_draw(1u, TX_PAGE0, 0u, 0u, TX_GLYPH, r + " relocated record page");
    expect_words(OUT, open_words(OUT), r + " open");
    tx_close(0u, r);
    expect_words(OUT + TX_OPEN, close_words(), r + " close");
    tx_close(1u, r);
}

void text_group1() {
    const std::string g = "text1";
    tx_require_builders(g);
    tx_occurrence_pages(g + " occurrence pages");
    tx_direct_ownership(g + " direct ownership");
}

// ---- Contract 2: bounded strings and admitted charge -----------------------------------------------------------

struct TxString {
    const char* label;
    uint32_t address;
    std::string bytes;
    bool terminate;
    uint32_t result;  // record(): 0 unowned, 1 owned but refused, 2 admitted
    uint32_t length;
};

void text_group2() {
    const std::string g = "text2 strings";
    Setup s;
    setup(s);
    tx_require_spans(g);
    {
        const std::string u = g + " unowned";
        tx_next_construction();
        tx_put_string(tx_long(), "WARP", true);
        tx_vector(REC, 1u);
        tx_put_row(REC, TX_XY, tx_long());
        eq(tx_pushed(REC, u), 0u, u + " push outside any scope");
        tx_enter(A_BUFFERS, u);
        eq(tx_record(REC, u), 0u, u + " record() 0 means unowned");
        eq(word(A_BUFFERS), OUT, u + " no output");
        eq(word(TEXT + TXT_SPENT), 0u, u + " no charge");
        tx_close(1u, u);
        eq(word(A_BUFFERS), OUT, u + " no close");
    }
    const TxString cases[] = {
        {"ordinary", tx_long(), "WARP", true, 2u, 4u},
        {"NUL at the last mapped byte", TX_TAIL + 0xCu, "abc", true, 2u, 3u},
        {"empty", tx_long(), "", true, 1u, 0u},
        {"four non-NUL tail bytes at 0x80FFFFFC", TX_TAIL + 0xCu, "abcd", false, 1u, 0u},
        {"start 0x7FFFFFF0 below RDRAM", 0x7FFFFFF0u, "", false, 1u, 0u},
        {"start 0x81000000 at the RDRAM end", TX_RAM_END, "", false, 1u, 0u},
        {"exactly 128 bytes then NUL", tx_long(), std::string(128u, 'a'), true, 2u, 128u},
        {"129 bytes then NUL", tx_long(), std::string(129u, 'a'), true, 1u, 0u},
    };
    for (const TxString& k : cases) {
        const std::string w = g + " " + k.label;
        tx_next_construction();
        if (k.terminate || !k.bytes.empty()) tx_put_string(k.address, k.bytes, k.terminate);
        tx_vector(REC, 1u);
        tx_put_row(REC, TX_XY, k.address);
        eq(tx_scope(1u, TX_PAGE0, 0u, w), 1u, w + " scope opens");
        eq(tx_pushed(REC, w), 1u, w + " the record is owned");
        eq(tx_scope(0u, 0u, 0u, w), 0u, w + " scope closes");
        tx_enter(A_BUFFERS, w);
        const uint32_t c = word(A_BUFFERS);
        eq(word(TEXT + TXT_SPENT), 0u, w + " fresh construction charge");
        eq(tx_record(REC, w), k.result, w + " record() result");
        if (k.result == 2u) {
            const uint32_t charge = 4u * (40u + 8u + 36u * k.length);
            eq(word(TEXT + TXT_SPENT), charge, w + " whole-record charge");
            tx_expect_draw(1u, TX_PAGE0, 0u, 0u, charge - (TX_OPEN + TX_CLOSE), w + " admitted");
            eq(word(A_BUFFERS), c + TX_OPEN, w + " open only (160 bytes)");
            expect_words(c, open_words(c), w + " open words");
            if (k.length == 128u) {
                eq(charge, 18624u, w + " full-line charge");
                eq(word(CAMERA + CAM_CONTROL + CAM_MAIN_BASE), CAMERA_MAIN, w + " actual MAIN base");
                eq(word(CAMERA + CAM_CONTROL + CAM_MAIN_END), CAMERA_REDIRECTED, w + " actual MAIN end");
                require(uint64_t(c) + 18624u + KEPT <= uint64_t(CAMERA_REDIRECTED),
                    mode_tag() + " " + w + ": the actual camera MAIN tail cannot reserve 18624 plus KEPT");
            }
            tx_close(0u, w);
            expect_words(c + TX_OPEN, close_words(), w + " prepaid close");
            eq(word(A_BUFFERS), c + TX_OPEN + TX_CLOSE, w + " cursor after the prepaid close");
        } else {
            eq(word(TEXT + TXT_SPENT), 0u, w + " no charge");
            tx_expect_draw(0u, 0u, 0u, 0u, 0u, w + " no bracket");
            eq(word(A_BUFFERS), c, w + " no cursor advance");
            require_pattern(c, c + TX_OPEN, 0xC5u, w + " no open words");
            tx_close(0u, w);
            eq(word(A_BUFFERS), c, w + " no close for a refused record");
        }
        const uint32_t after = word(A_BUFFERS);
        tx_close(1u, w);
        eq(word(A_BUFFERS), after, w + " close(1) adds no second close");
        eq(word(TEXT + TXT_COUNT), 0u, w + " ownership consumed");
        tx_reset_output(w);
    }
}

// ---- Contract 3: whole record, decoding and the motion illustration --------------------------------------------

// Historical scalar example on 320x240: (400,200)-(432,232), ST 0, step 0x0400.
void tx_historical_corners(uint32_t glyph, const std::string& what) {
    const int32_t x[4] = {-240, -208, -240, -208}, y[4] = {280, 280, 248, 248};
    const int32_t s[4] = {0, 512, 0, 512}, t[4] = {0, 0, 512, 512};
    for (uint32_t k = 0u; k < 4u; ++k) {
        const uint32_t xy = word(glyph + 8u + 16u * k), st = word(glyph + 16u + 16u * k);
        const std::string w = what + " historical vertex " + std::to_string(k);
        tx_int(tx_hi(xy), x[k], w + " x");
        tx_int(tx_lo(xy), y[k], w + " y");
        tx_int(640 + tx_hi(xy), (k & 1u) ? 432 : 400, w + " 640+x inverts to the original quarter-pixel x");
        tx_int(480 - tx_lo(xy), (k & 2u) ? 232 : 200, w + " 480-y inverts to the original quarter-pixel y");
        tx_int(tx_hi(st), s[k], w + " S");
        tx_int(tx_lo(st), t[k], w + " T");
        eq(word(glyph + 12u + 16u * k), 0u, w + " z word");
        eq(word(glyph + 20u + 16u * k), 0xFFFFFFFFu, w + " color word");
    }
}

void tx_whole_record(uint32_t cut, bool fourth, const std::string& what) {
    tx_put_string(tx_short(0u), "ABC", true);
    const uint32_t c = tx_admit(320u, 240u, tx_short(0u), cut, what);
    const uint32_t flags = cut ? TX_SKIP_ALL : TX_SIMPLE_VERTS;
    eq(word(TEXT + TXT_SPENT), 624u, what + " charge is projection 192 plus 3 x 144, not the 696 output bytes");
    eq(word(A_BUFFERS), c + TX_OPEN, what + " cursor after the open bracket");
    tx_expect_draw(1u, TX_PAGE0, cut, 0u, 3u * TX_GLYPH, what + " admitted");
    expect_words(c, open_words(c), what + " all 40 open words");
    const TxRect rects[3] = {
        {0u, 400, 200, 432, 232, 0, 0, 0x400, 0x400},        // historical 8x8 scalar example
        {0u, 400, 200, 432, 232, 0x40, 0x20, 0x200, 0x400},  // adjusted ST (word3 0x00400020), half scale (word5 0x02000400)
        {0u, 432, 200, 464, 232, 0, 0, 0x400, 0x400},        // 8 px to the right
    };
    uint32_t at = c + TX_OPEN;
    uint32_t glyph_at[3] = {};
    for (uint32_t g = 0u; g < 3u; ++g) {
        const std::string w = what + " glyph " + std::to_string(g);
        const std::array<uint32_t, 6> words = tx_rect_words(rects[g]);
        for (uint32_t i = 0u; i < 6u; ++i) put(at + 4u * i, words[i]);
        put(A_BUFFERS, at + TX_RECT);  // B62CC's published cursor = rectangle + 24
        eq(tx_glyph(A_BUFFERS, at, w), 1u, w + " converts");
        const TxQuad q = tx_expect_quad(rects[g], 320, 240);
        require(q.ok, mode_tag() + " " + w + ": controlled rectangle outside s16");
        expect_words(at, {0u, 0u, 0u, 0u, 0u, 0u}, w + " six original words retired");
        expect_words(at + TX_RECT, glyph_packet(at + TX_RECT, TX_PAGE0 + g, flags, q.xy, q.st), w + " all 36 glyph words");
        eq(word(A_BUFFERS), at + TX_RECT + TX_GLYPH, w + " exact cursor");
        tx_expect_draw(1u, TX_PAGE0, cut, g + 1u, (2u - g) * TX_GLYPH, w);
        glyph_at[g] = at + TX_RECT;
        at += TX_RECT + TX_GLYPH;
    }
    tx_historical_corners(glyph_at[0], what);
    // D19's clipped rectangle uses a different ST/step input; this half-scale assertion is separate.
    tx_int(tx_hi(word(glyph_at[1] + 16u)), 128, what + " half-scale initial S");
    tx_int(tx_lo(word(glyph_at[1] + 16u)), 64, what + " half-scale initial T");
    tx_int(tx_hi(word(glyph_at[1] + 32u)), 384, what + " half-scale right S");
    if (fourth) {
        const std::string w = what + " fourth rectangle";
        const std::array<uint32_t, 6> words = tx_rect_words(rects[0]);
        for (uint32_t i = 0u; i < 6u; ++i) put(at + 4u * i, words[i]);
        put(A_BUFFERS, at + TX_RECT);
        eq(tx_glyph(A_BUFFERS, at, w), 0u, w + " after the three-glyph charge stays original");
        expect_words(at, std::vector<uint32_t>(words.begin(), words.end()), w + " original words kept");
        eq(word(A_BUFFERS), at + TX_RECT, w + " its own 24 published bytes, no conversion advance");
        tx_expect_draw(1u, TX_PAGE0, cut, 3u, 0u, w);
        at += TX_RECT;
    }
    tx_close(0u, what + " close(0)");
    expect_words(at, close_words(), what + " all 8 close words");
    eq(word(A_BUFFERS), at + TX_CLOSE, what + " cursor after one close");
    eq(at + TX_CLOSE - c, fourth ? 720u : 696u, what + " record bytes: open, three retired triples and glyphs, close");
    eq(word(TEXT + TXT_DRAW_OPEN), 0u, what + " bracket closed");
    eq(word(TEXT + TXT_DRAW_BASE), 0u, what + " draw base cleared");
    tx_close(1u, what + " close(1)");
    eq(word(A_BUFFERS), at + TX_CLOSE, what + " close(1) adds no second close");
    eq(word(TEXT + TXT_COUNT), 0u, what + " ownership consumed");
    eq(word(TEXT + TXT_BUFFERS), 0u, what + " traversal buffers cleared");
    tx_expect_draw(0u, 0u, 0u, 0u, 0u, what + " traversal state cleared");
    CommandReader r;
    read_commands(c, at + TX_CLOSE, r, what);
    require(r.glyph_ids == std::vector<uint32_t>{TX_PAGE0, TX_PAGE0 + 1u, TX_PAGE0 + 2u},
        mode_tag() + " " + what + ": glyph IDs are not consecutive base, base+1, base+2");
    require(r.glyph_flags == std::vector<uint32_t>(3u, flags), mode_tag() + " " + what + ": glyph cut flags");
    require(r.projection_ids == std::vector<uint32_t>{TX_PROJECTION_ID}, mode_tag() + " " + what + ": projection group");
    eq(r.branches, 4u, what + " branches over inline data");
    eq(r.vertex_loads, 3u, what + " vertex loads");
    eq(r.perspective_on, 3u, what + " texture perspective set once per glyph and restored");
    eq(r.textures, 0u, what + " conversion packets add no D7 texture command");
    eq(r.noops, 9u, what + " retired original triples");
    eq(r.original_words, fourth ? 3u : 0u, what + " original rectangle words kept");
    tx_reset_output(what);
}

void tx_refusal_shapes(const std::string& what) {
    tx_put_string(tx_short(1u), "A", true);
    const uint32_t c = tx_admit(320u, 240u, tx_short(1u), 0u, what);
    eq(word(TEXT + TXT_SPENT), 336u, what + " one-glyph charge");
    const TxRect normal{0u, 400, 200, 432, 232, 0, 0, 0x400, 0x400};
    std::array<uint32_t, 6> opcode = tx_rect_words(normal);
    opcode[0] = (opcode[0] & 0x00FFFFFFu) | 0xE5000000u;
    TxRect tile = normal;
    tile.tile = 2u;
    TxRect empty = normal;
    empty.lrx = normal.ulx;
    const std::array<uint32_t, 6> shapes[3] = {opcode, tx_rect_words(tile), tx_rect_words(empty)};
    const char* const labels[3] = {"wrong opcode", "nonzero tile", "empty rectangle"};
    uint32_t at = c + TX_OPEN;
    for (uint32_t k = 0u; k < 3u; ++k) {
        const std::string w = what + " " + labels[k];
        for (uint32_t i = 0u; i < 6u; ++i) put(at + 4u * i, shapes[k][i]);
        put(A_BUFFERS, at + TX_RECT);
        eq(tx_glyph(A_BUFFERS, at, w), 0u, w + " refused");
        expect_words(at, std::vector<uint32_t>(shapes[k].begin(), shapes[k].end()), w + " stays original");
        eq(word(A_BUFFERS), at + TX_RECT, w + " no glyph output");
        tx_expect_draw(1u, TX_PAGE0, 0u, 0u, TX_GLYPH, w + " no glyph advancement or charge consumption");
        at += TX_RECT;
    }
    const std::string f = what + " foreign buffers";
    const std::array<uint32_t, 6> valid = tx_rect_words(normal);
    for (uint32_t i = 0u; i < 6u; ++i) put(at + 4u * i, valid[i]);
    put(A_BUFFERS, at + TX_RECT);
    const uint32_t alt_cursor = word(ALT);
    eq(tx_glyph(ALT, at, f), 0u, f + " refused");
    expect_words(at, std::vector<uint32_t>(valid.begin(), valid.end()), f + " original words undisturbed");
    eq(word(A_BUFFERS), at + TX_RECT, f + " real buffer cursor undisturbed");
    eq(word(ALT), alt_cursor, f + " foreign buffer cursor undisturbed");
    tx_expect_draw(1u, TX_PAGE0, 0u, 0u, TX_GLYPH, f + " glyph state undisturbed");
    const std::string o = what + " own buffers";
    eq(tx_glyph(A_BUFFERS, at, o), 1u, o + " the valid rectangle converts afterward");
    const TxQuad q = tx_expect_quad(normal, 320, 240);
    expect_words(at, {0u, 0u, 0u, 0u, 0u, 0u}, o + " retired");
    expect_words(at + TX_RECT, glyph_packet(at + TX_RECT, TX_PAGE0, TX_SIMPLE_VERTS, q.xy, q.st), o + " glyph words");
    tx_expect_draw(1u, TX_PAGE0, 0u, 1u, 0u, o);
    for (uint32_t k = 0u; k < 3u; ++k) {
        expect_words(c + TX_OPEN + TX_RECT * k, std::vector<uint32_t>(shapes[k].begin(), shapes[k].end()),
            what + " refused " + labels[k] + " still original");
    }
    const uint32_t tail = at + TX_RECT + TX_GLYPH;
    eq(word(A_BUFFERS), tail, what + " cursor after the converted glyph");
    tx_close(0u, what + " close(0)");
    expect_words(tail, close_words(), what + " exactly one close");
    eq(word(A_BUFFERS), tail + TX_CLOSE, what + " cursor after close(0)");
    tx_close(1u, what + " close(1)");
    eq(word(A_BUFFERS), tail + TX_CLOSE, what + " close(1) adds no second close");
    eq(word(TEXT + TXT_BUFFERS), 0u, what + " traversal buffers cleared");
    eq(word(TEXT + TXT_COUNT), 0u, what + " ownership cleared");
    tx_expect_draw(0u, 0u, 0u, 0u, 0u, what + " traversal state cleared");
    const std::string u = what + " after close(1)";
    tx_enter(A_BUFFERS, u);
    eq(tx_record(REC, u), 0u, u + " unowned record");
    eq(word(A_BUFFERS), tail + TX_CLOSE, u + " emits nothing");
    tx_close(1u, u);
    tx_reset_output(what);
}

// Output-data/arithmetic illustration only. No RT64, GPU, pixel or interpolation behaviour is executed or accepted.
void tx_motion(const std::string& what) {
    tx_put_string(tx_short(2u), "A", true);
    const TxRect rects[2] = {{0u, 400, 200, 432, 232, 0, 0, 0x400, 0x400}, {0u, 432, 200, 464, 232, 0, 0, 0x400, 0x400}};
    std::vector<uint32_t> packets[2];
    for (uint32_t k = 0u; k < 2u; ++k) {
        const std::string w = what + " construction " + std::to_string(k + 1u);
        const uint32_t c = tx_admit(320u, 240u, tx_short(2u), 0u, w);
        const uint32_t rect = c + TX_OPEN;
        const std::array<uint32_t, 6> words = tx_rect_words(rects[k]);
        for (uint32_t i = 0u; i < 6u; ++i) put(rect + 4u * i, words[i]);
        put(A_BUFFERS, rect + TX_RECT);
        eq(tx_glyph(A_BUFFERS, rect, w), 1u, w + " glyph ordinal 0 converts");
        const TxQuad q = tx_expect_quad(rects[k], 320, 240);
        expect_words(rect + TX_RECT, glyph_packet(rect + TX_RECT, TX_PAGE0, TX_SIMPLE_VERTS, q.xy, q.st), w + " glyph words");
        for (uint32_t i = 0u; i < 36u; ++i) packets[k].push_back(word(rect + TX_RECT + 4u * i));
        tx_close(0u, w);
        tx_close(1u, w);
        tx_reset_output(w);
    }
    eq(packets[0][21], TX_PAGE0, what + " construction 1 explicit ID");
    eq(packets[1][21], packets[0][21], what + " same explicit ID in both constructions");
    eq(packets[0][22], TX_SIMPLE_VERTS, what + " construction 1 SimpleVerts");
    eq(packets[1][22], TX_SIMPLE_VERTS, what + " construction 2 SimpleVerts");
    const int32_t x1 = tx_hi(packets[0][2]), x2 = tx_hi(packets[1][2]);
    tx_int(x2 - x1, 32, what + " actual x delta in quarter pixels");
    const int32_t halfway = 640 + (x1 + (x2 - x1) / 2);
    const int32_t latest = rects[1].ulx;
    tx_int(halfway, 416, what + " arithmetic halfway (illustration)");
    tx_int(latest, 432, what + " latest rectangle x (illustration)");
    require(halfway != latest, mode_tag() + " " + what + ": illustration lost its distinction");
}

void text_group3() {
    const std::string g = "text3";
    tx_require_builders(g);
    Setup s;
    setup(s);
    tx_require_spans(g);
    tx_whole_record(0u, false, g + " three-glyph record (cut 0)");
    tx_whole_record(1u, true, g + " three-glyph record (cut 1) and a fourth rectangle");
    tx_refusal_shapes(g + " decode/foreign refusals");
    tx_motion(g + " motion illustration");
}

// ---- Contract 4: retained 2048 reciprocal pairs ----------------------------------------------------------------

void text_group4() {
    const std::string g = "text4 reciprocal";
    tx_require_builders(g);
    Setup s;
    setup(s);
    tx_require_spans(g);
    tx_put_string(tx_short(0u), "A", true);
    for (uint32_t w = 1u; w <= 2048u; ++w) {
        const uint32_t h = 2049u - w;
        const std::string what = g + " w" + std::to_string(w) + " h" + std::to_string(h);
        tx_require_nearest(what);
        const uint32_t c = tx_admit(w, h, tx_short(0u), 0u, what);
        eq(word(A_BUFFERS), c + TX_OPEN, what + " open bracket length");
        eq(word(TEXT + TXT_WIDTH), w, what + " width");
        eq(word(TEXT + TXT_HEIGHT), h, what + " height");
        expect_words(c, open_words_sized(c, w, h), what + " open words with independent IEEE reciprocal bits");
        tx_close(1u, what);
        expect_words(c + TX_OPEN, close_words(), what + " close words");
        eq(word(A_BUFFERS), c + TX_OPEN + TX_CLOSE, what + " exactly one close");
        eq(word(TEXT + TXT_DRAW_OPEN), 0u, what + " bracket closed");
        tx_reset_output(what);
    }
}

// ---- Contract 5: retained 220 signed glyph inputs --------------------------------------------------------------

void text_group5() {
    const std::string g = "text5 signed glyph";
    tx_require_builders(g);
    const int32_t spans[4] = {1, 7, 32, 4095};
    const int32_t steps[11] = {-32768, -1025, -129, -128, -1, 0, 1, 127, 128, 1024, 32767};
    const int32_t sts[5] = {-32768, -1, 0, 1, 32767};
    Setup s;
    setup(s);
    tx_require_spans(g);
    tx_put_string(tx_short(0u), "A", true);
    uint32_t converted = 0u, refused = 0u, cases = 0u;
    for (int32_t span : spans) {
        for (uint32_t di = 0u; di < 11u; ++di) {
            for (uint32_t si = 0u; si < 5u; ++si) {
                const int32_t origin = span == 4095 ? 0 : 400;
                const TxRect r{0u, origin, origin, origin + span, origin + span, sts[si], sts[(si + 2u) % 5u], steps[di],
                    steps[(di + 5u) % 11u]};
                const std::string what = g + " span" + std::to_string(span) + " step" + std::to_string(di) + " st" +
                    std::to_string(si);
                const uint32_t c = tx_admit(320u, 240u, tx_short(0u), 0u, what);
                const uint32_t rect = c + TX_OPEN, glyph = rect + TX_RECT;
                const std::array<uint32_t, 6> words = tx_rect_words(r);
                for (uint32_t i = 0u; i < 6u; ++i) put(rect + 4u * i, words[i]);
                put(A_BUFFERS, glyph);
                const TxQuad q = tx_expect_quad(r, 320, 240);
                const uint32_t done = tx_glyph(A_BUFFERS, rect, what);
                if (q.ok) {
                    eq(done, 1u, what + " converts");
                    expect_words(rect, {0u, 0u, 0u, 0u, 0u, 0u}, what + " six original words retired");
                    expect_words(glyph, glyph_packet(glyph, TX_PAGE0, TX_SIMPLE_VERTS, q.xy, q.st), what + " all 36 words");
                    eq(word(A_BUFFERS), glyph + TX_GLYPH, what + " cursor after one glyph");
                    tx_expect_draw(1u, TX_PAGE0, 0u, 1u, 0u, what + " converted");
                    ++converted;
                } else {
                    eq(done, 0u, what + " s16 refusal");
                    expect_words(rect, std::vector<uint32_t>(words.begin(), words.end()), what + " six words unchanged");
                    eq(word(A_BUFFERS), glyph, what + " cursor unchanged");
                    tx_expect_draw(1u, TX_PAGE0, 0u, 0u, TX_GLYPH, what + " draw_glyph and left unchanged");
                    ++refused;
                }
                tx_close(1u, what);
                tx_reset_output(what);
                ++cases;
            }
        }
    }
    eq(cases, 220u, g + " historical input count");
    require(converted != 0u && refused != 0u, mode_tag() + " " + g + ": the 220 inputs did not include both outcomes");
}
