// Scenario families for baseline_model_operation_test.cpp (included once, after the doubles).
// Synthetic data seeds and literal goldens only. No model algorithm is re-implemented here.
namespace mf {
// Minimal synthetic model words shared by the ordinary cases.
void model_at(uint32_t m) {
    wr(m + 4u, 0x40u);
    wh(m + 8u, 0x100u);
    wh(m + 10u, 0u);
    wr(m + 12u, 0x200u);
    wr(m + 16u, 0x400u);
    wh(m + 0x104u, 2u);
    wh(m + 0x412u, 10u);
    wh(m + 0x414u, 20u);
}
void gfx_reset() {
    wr(BUF, G0);
    wr(BUF + 4u, MPOOL);
    for (uint32_t a = G0 - 64u; a < G0 + 4096u; a += 4u) {
        wr(a, FILL);
    }
}
// One MODEL_INITIALIZERS_01 symbol: the loaded linked image must already hold its magic and layout words.
void linked_initializer(uint32_t at, uint32_t magic, uint32_t layout, const char* symbol) {
    const uint32_t got_magic = rw(at);
    const uint32_t got_layout = rw(at + 4u);
    req(got_magic == magic, std::string(symbol) + " magic " + hex(got_magic) + " is not the linked initializer " + hex(magic));
    req(got_layout == layout, std::string(symbol) + " layout " + hex(got_layout) + " is not the linked initializer " + hex(layout));
}
void fresh() {
    ram.assign(RAM_BYTES, 0);
    R = ram.data();
    ev.clear();
    hook.clear();
    s = Script{};
    cur_sp = 0;
    graphs = 0;
    depth = 0;
    failure.clear();
    for (int32_t& x : model_section_backing) {
        x = 0;
    }
    const auto& im = image();
    req(im.size() == MODEL_FIXTURE_IMAGE_BYTES, "pinned linked image present with its bound size");
    for (size_t i = 0; i < im.size(); ++i) {
        wb(MODEL_FIXTURE_IMAGE_ORIGIN + uint32_t(i), im[i]);
    }
    // MODEL_INITIALIZERS_01 (original frozen MODEL image abb4216f..., MODEL_OPERATION_BINDINGS_01): asserted in the
    // loaded image, never written, before the actual frame_begin.
    linked_initializer(kBk, 0x424B5031u, 1u, "tooie_bk_state");
    linked_initializer(kBks, 0x424B5331u, 2u, "tooie_bk_shadow");
    linked_initializer(kSs, 0x42524731u, 5u, "tooie_render_bridge_state");
    // Original synthetic data and mutable caller preconditions.
    wf(C82C, 30000.0f);
    wf(C830, 1.0f);
    const uint32_t colors[8] = {10, 20, 30, 0, 40, 50, 60, 255};
    for (uint32_t i = 0; i < 8u; ++i) {
        wr(COL + 4u * i, colors[i]);
    }
    for (uint32_t d = 0; d < 5u; ++d) {
        wr(ROWS + 8u * d, rowop(d));
        wr(ROWS + 8u * d + 4u, rowtr(d));
    }
    gfx_reset();
    model_at(MODEL);
    model_at(MODEL2);
    wv(POS, 1, 2, 3);
    wv(ROT, 0.5f, 0, 0);
    wv(EXTRA, 7, 8, 9);
    wr(D558, CAM_MATRIX);
    wr(D500, CAM_PTR);
    gcall(candidate::tooie_bk_frame_begin);
}
void next_frame() {
    gcall(candidate::tooie_bk_frame_begin);
    gfx_reset();
    ev.clear();
    graphs = 0;
}
// Ordinary prefix: seg1, seg2, pipe sync, pipeline, cycle, blend, prim, env, Z clear, seg3. Returns G0+80.
uint32_t prefix(uint32_t tex = MODEL + 0x100u, uint32_t n = 2u, uint32_t fa = 0x0A141E00u, uint32_t fbw = 0x28323CFFu, uint32_t seg3 = rowop(0)) {
    words(G0, {
        0xDB060004u, ph(MODEL + 0x418u),      // segment 1
        0xDB060008u, ph(tex + 8u + 8u * n),   // segment 2
        0xE7000000u, 0u,                      // pipe sync
        0xE3000800u, 0x800000u,               // pipeline
        0xE3000A01u, 0x100000u,               // cycle
        0xF9000000u, 0x80u,                   // blend
        0xFA000000u, fa,                      // primitive
        0xFB000000u, fbw,                     // environment
        0xD9FFFFFEu, 0u,                      // Z clear
        0xDB06000Cu, ph(seg3)},               // segment 3
        "ordinary prefix");
    return G0 + 80u;
}
void camera() {
    wr(kCs + uint32_t(offsetof(TooieCameraState, owner_frame)), STACK);
    wr(CTL(epoch), 1u);
    wr(CTL(active), 1u);
    wr(CTL(main_base), GPOOL);
    wr(CTL(main_begin), GPOOL);
    wr(CTL(main_end), GPOOL + TOOIE_CAMERA_M_BYTES);
    wr(CTL(main_extra), 8u);
    wr(CTL(latch), 0u);
    wr(CTL(main_reserve), 0u);
    wr(BRW(epoch), 1u);
}
void saved_world() {
    wr(SAV(matrix), CAM_MATRIX);
    wr(SAV(camera), CAM_PTR);
    wr(SAV(birth), 7u);
    wr(SAV(view), 0u);
    wr(SAV(revision), 3u);
    wr(SAV(scale), 0x3F800000u);
    wr(SAV(id), CAM_ID);
    wr(SAV(role), TOOIE_CAMERA_WORLD_INITIAL);
    wr(SAV(epoch), 1u);
    wr(SAV(valid), 1u);
    wr(SAV(policy), 0x02008AAAu);
    const uint32_t r = kCs + uint32_t(offsetof(TooieCameraState, camera));
    wr(r, CAM_PTR);
    wr(r + 4u, 7u);
    wr(r + 8u, 3u);
    wr(r + 12u, 1u);
    wr(r + 16u, CAM_ID);
    wr(r + 32u, 0x3F800000u);
}
// Existing source-backed actor-palette synthetic seed. The model keeps its cached pose and an independent texture section.
void palette_seed() {
    // Display-list pools.
    wr(0x8007BCD0u, GPOOL);
    wr(0x8007BCD8u, MPOOL);
    // Actor vector words.
    wr(0x80136EE0u, PA_VEC);
    wr(PA_VEC, 0x100u);
    wr(PA_VEC + 4u, PA_ACTOR);
    wr(PA_VEC + 8u, PA_ACTOR + 0x200u);
    wr(PA_VEC + 12u, PA_ACTOR + 0x200u);
    wb(ALIVE, 0xC0u);
    for (uint32_t slot = 0; slot < 2u; ++slot) {
        const uint32_t d = DESCR + slot * 0x30u;
        wr(PA_ACTOR + slot * 0x100u, d);
        wh(d + 0x14u, 0x880u);
        wh(d + 0x16u, 0x1234u);
        wh(d + 0x1Au, slot << 5);
        wr(BRW(births) + slot * 4u, slot + 1u);
    }
    wr(PA_DATA + 0x38u, 0x80107C2Cu);
    // Cached pose: two matrices, identity diagonals.
    wr(PA_POSE, 2u);
    wr(PA_POSE + 4u, 2u);
    for (uint32_t mtx = 0; mtx < 3u; ++mtx) {
        for (uint32_t i = 0; i < 4u; ++i) {
            wr(PA_POSE + 0x10u + mtx * 64u + i * 20u, 0x3F800000u);
        }
    }
    wr(0x80136E70u, PA_POOL);
    wh(PA_POOL, 0x40u);
    wh(PA_POOL + 2u, 4u);
    const uint32_t cls = PA_CLASSES + 20u;
    wh(cls, 1u);
    wh(cls + 2u, 1u);
    wb(cls + 4u, 1u);
    wb(cls + 5u, 1u);
    wh(0x80124740u + 12u, 0x730u);
    wh(0x80124740u + 14u, 9u);
    // Palette model with an independent texture section.
    const uint32_t m = PA_MODEL;
    wr(m + 4u, 0x100u);
    wh(m + 8u, 0x600u);
    wh(m + 10u, 0x40u);
    wr(m + 12u, 0x200u);
    wr(m + 16u, 0x400u);
    wr(m + 0x18u, 0x40u);
    for (uint32_t leaf = 0; leaf < 2u; ++leaf) {
        const uint32_t node = m + 0x100u + leaf * 32u;
        const uint32_t dl = m + 0x208u + leaf * 64u;
        wr(node, 12u);
        wr(node + 4u, leaf ? 0u : 32u);
        wh(node + 8u, 1u);
        wh(node + 10u, leaf + 1u);
        wr(node + 12u, 16u);
        wr(node + 16u, 3u);
        wh(node + 24u, leaf * 8u);
        const uint32_t list[12] = {
            0xDA380002u, 0x05000000u + leaf * 64u,
            0x01001002u, 0x01000000u,
            0xDE000000u, 0x03000040u,
            0xDE000000u, 0x07000000u,
            0xD8380002u, 64u,
            0xDF000000u, 0u};
        for (uint32_t w = 0; w < 12u; ++w) {
            wr(dl + 4u * w, list[w]);
        }
    }
    wr(PA_DISPATCH + 12u, 0x800DD024u);
    wr(PA_DISPATCH + 48u, 0x800DD56Cu);
    wr(0x80123198u, PA_DISPATCH);
    wr(0x8012CF8Cu, PA_DISPATCH);
    wr(ROWS, 0x8011B9B0u);
    wr(ROWS + 4u, 0x8011E530u);
    for (uint32_t t : {0x8011B9F0u, 0x8011E570u, 0x80123418u, 0x80123428u}) {
        wr(t, t < 0x80123418u ? 0xE200001Cu : 0xD9FFFFFFu);
        wr(t + 8u, 0xDF000000u);
    }
    wr(BRW(epoch), 1u);
    wr(BRW(silo_depth), 1u);
    // Staged palette context words 0..7 and slot (source-backed premise of the successful fallback case).
    const uint32_t owner[8] = {PA_ACTOR, DESCR, 1u, 0x08801234u, 0u, 0u, 1u, BUF};
    for (uint32_t i = 0; i < 8u; ++i) {
        wr(BRW(palette_context) + 4u * i, owner[i]);
    }
    wr(ACW(slot), 0u);
    wr(PRE, PALETTE_PRE);
    wr(PREARG, PA_ACTOR);
    wr(CTX + 0x18u, m + 0x200u);
    wr(CTX + 0x1Cu, m + 0x400u);
    wr(CTX + 0x20u, PA_POSE);
    wr(CA18, 0x1234u);
    wr(ALPHA, 255u);
    wr(0x8012C854u, 1u);
    wr(0x8012C858u, 0u);
    camera();
    saved_world();
}
// One deforming vertex: integer (1,2,3); deform point (4,5,6) through pose -1 = identity plus (10,20,30) gives float (14,25,36).
void float_model() {
    wh(MODEL + 10u, 0x40u);
    wr(MODEL + 0x18u, 0x40u);
    wr(MODEL + 0x28u, 0x800u);
    const uint32_t g[10] = {0u, 1u, 0xFFFFu, 1u, 0u, 4u, 5u, 6u, 0u, 0xFFFEu};
    for (uint32_t i = 0; i < 10u; ++i) {
        wh(MODEL + 0x800u + 2u * i, g[i]);
    }
    for (uint32_t i = 0; i < 16u; ++i) {
        wf(ANIM + 0x10u + 4u * i, i % 5u ? 0.0f : 1.0f);
    }
    wv(ANIM + 0x10u + 48u, 10, 20, 30);
    wh(MODEL + 0x416u, 2u);
    wh(MODEL + 0x418u, 1u);
    wh(MODEL + 0x41Au, 2u);
    wh(MODEL + 0x41Cu, 3u);
    wr(CTX + 0x20u, ANIM);
    wr(BKW(cur_drawn_model_transform_id), 0x50000100u);   // declared incoming owner ID
}
// This frame's float position buffer (bk_float layout1 double buffer).
uint32_t float_positions() {
    return KF_POS + (rw(KF_FRAME) & 1u) * 65536u * 4u;
}
float posf(uint32_t i) {
    return bf(rw(float_positions() + 4u * i));
}
void appearance() {
    wh(MODEL + 10u, 0x10u);
    wr(C838, 1u);
    wb(CA11, 0u);
    wr(CA08, 0x11112222u);
    wr(CA0C, 0x33334444u);
    const uint32_t rows[6] = {CB_BEGIN0, GEO0, CB_END0, CB_BEGIN1, GEO1, CB_END1};
    for (uint32_t i = 0; i < 6u; ++i) {
        wr(APPEAR + 4u * i, rows[i]);
    }
    wr(PRE, CB_PRE);
    wr(PREARG, 0xAAAA0001u);
    wr(POST, CB_POST);
    wr(POSTARG, 0xBBBB0002u);
}
constexpr uint32_t sid(uint32_t slot, uint32_t route, uint32_t ordinal, uint32_t view, uint32_t phase) {
    return 0x2001C000u + ((slot * 66u + route) * 4u + ordinal) * 7168u + (view * 7u + phase) * 256u;
}
using U2 = std::pair<uint32_t, uint32_t>;

// 1. Ordinary success: event order, publication, matrix word, graph, pop, root restoration, reset boundary.
void c01_basic() {
    fresh();
    const uint32_t roots = rw(DIAG(roots));
    req(draw(MODEL) == MODEL, "returns the effective model word");
    order({"E39A8", "EE7F8", "EFB24", "mlAbsF", "mlAbsF", "mlAbsF", "EEF94", "E42C0", "VTP", "VTP", "VTP", "19CD4", "19750",
        "mlMtxGet", "mlMtxApply", "EE7F8", "DE2A4", "DE318"}, {}, "exact original boundary order");
    const uint32_t at = prefix();
    words(at, {0xDA380002u, MPOOL, 0xDE2A4001u, MODEL + 0x40u, 0xD8380002u, 0x40u, FILL}, "virtual DA380002, graph, D8380002/40, untouched sentinel");
    const auto& g = one("DE2A4");
    req(g[G_B] == BUF && g[G_GFX] == at + 8u && g[G_MTX] == MPOOL + 64u, "graph receives published gfx/mtx");
    req(in_frame(g[G_POS]) && nth("EE7F8")[0] == g[G_POS] && nth("EE7F8")[1] == POS, "context position is this invocation's local");
    req(g[G_SCALE] == fb(1.25f) && g[G_ROT] == ROT && g[G_EXTRA] == EXTRA && g[G_AROT] == 0u && g[G_CEB8] == fb(0.5f) && g[G_ROOTS] == 1u,
        "published rotation/scale/extra and open root before the graph");
    const auto& z = one("DE318");
    req(z[0] == at + 24u && z[1] == MPOOL + 64u && z[3] == 0u, "pop published and actual root closed at the reset boundary");
    req(rw(DIAG(roots)) == roots + 1u && in_frame(rw(KF_CAP)), "one actual root; segment key is the lexical cursor");
    req(nth("VTP", 0)[0] == MODEL + 0x418u && nth("VTP", 1)[0] == MODEL + 0x118u && nth("VTP", 2)[0] == rowop(0), "segment VTP inputs");
    fresh();
    req(draw(MODEL, 1.25f, 0u, 0u) == MODEL, "null position/rotation draw");
    req(count("EE7F8") == 0u && count("EFD24") == 2u && nth("EFD24", 1)[0] == CEB8 && one("DE2A4")[G_ROT] == 0u && one("19750")[1] == 0u,
        "null vectors take the actual zero-vector calls");
}
void reject_only(const std::vector<std::string>& expect, const std::string& why) {
    order(expect, {}, why);
    req(rw(BUF) == G0 && count("DE318") == 1u, why + ": no command, one reset");
}
// 2. Component, distance, LOD, frustum and late-resource rejects; norm sources.
void c02_rejects() {
    for (U2 t : {U2{0x46EA6000u, 1u}, U2{0xC6EA6001u, 0u}}) {
        fresh();
        s.diff_set = true;
        s.diff[1] = t.first;
        const uint32_t key = rw(KF_CAP);
        const uint32_t roots = rw(DIAG(roots));
        const uint32_t r = draw(MODEL);
        if (t.second) {
            req(r == MODEL && count("mlAbsF") == 3u, "component 30000 equality passes");
        } else {
            req(r == 0u, "component above 30000 rejects");
            reject_only({"E39A8", "EE7F8", "EFB24", "mlAbsF", "mlAbsF", "DE318"}, "component reject");
            req(rw(KF_CAP) == key && rw(DIAG(roots)) == roots, "no helper on an early exit");
        }
    }
    // Entry clear: a seeded stale C940 = 1 is cleared by the root before its component reject (no tail write needed).
    fresh();
    wr(C940, 1u);
    s.diff_set = true;
    s.diff[1] = 0xC6EA6001u;
    req(draw(MODEL) == 0u, "seeded component reject");
    req(rw(C940) == 0u && count("A9CAC") == 0u && one("DE318")[5] == 0u,
        "the entry clear leaves C940 0 after an early component reject, with no demo query");
    const std::vector<std::string> dist_reject = {"E39A8", "EE7F8", "EFB24", "mlAbsF", "mlAbsF", "mlAbsF", "EEF94", "E42C0", "DE318"};

    fresh();
    wh(MODEL + 0x412u, 1000u);
    s.dist = 30000.0f;
    req(draw(MODEL) == 0u, "distance equality rejects; LOD bound not below the reset distance");
    req(one("DE318")[2] == fb(30000.0f), "distance equality rejects; LOD bound not below the reset distance");
    reject_only(dist_reject, "distance reject");

    fresh();
    wh(MODEL + 0x412u, 1000u);
    s.dist = bf(0x46EA5FFFu);
    req(draw(MODEL) == MODEL, "distance just below passes");

    fresh();
    wh(MODEL + 0x412u, 1000u);
    s.dist = 15000.0f;
    s.mult = 0.5f;
    req(draw(MODEL) == 0u, "multiplied distance is inclusive");
    req(one("DE318")[2] == fb(15000.0f), "multiplied distance is inclusive");

    fresh();
    s.dist = 4000.0f;
    req(draw(MODEL) == 0u, "LOD 4000 inclusive: 10*1.25*1*50");
    req(one("DE318")[2] == fb(625.0f), "LOD 4000 inclusive: 10*1.25*1*50");

    fresh();
    s.dist = bf(0x4579FFFFu);
    req(draw(MODEL) == MODEL, "below LOD threshold keeps the reset distance");
    req(one("DE318")[2] == fb(30000.0f), "below LOD threshold keeps the reset distance");

    fresh();
    wh(MODEL + 0x412u, 0xFFFFu);
    wf(C830, 0.03f);
    s.dist = 5000.0f;
    const float lod = ((65535.0f * 0.25f) * 0.03f) * 50.0f;
    req(draw(MODEL, 0.25f) == MODEL, "unsigned norm 0xFFFF and left-to-right f32 LOD product");
    req(one("DE318")[2] == fb(lod), "unsigned norm 0xFFFF and left-to-right f32 LOD product");

    fresh();
    wr(C828, 1u);
    req(draw(MODEL) == MODEL, "model-relative global norm 20*1.25; frustum result kept");
    req(one("E3E8C")[1] == fb(25.0f) && in_frame(one("E3E8C")[0]) && one("DE318")[5] == 1u,
        "model-relative global norm 20*1.25; frustum result kept");
    req(count("A9CAC") == 0u && rw(C940) == 1u, "a true sphere result makes no demo query and stays published");

    fresh();
    wr(C828, 1u);
    s.visible = 2u;
    req(draw(MODEL) == MODEL, "a noncanonical nonzero sphere result draws");
    req(count("A9CAC") == 0u && one("DE318")[5] == 2u && rw(C940) == 2u,
        "a noncanonical nonzero sphere result is published unchanged, with no demo query");

    fresh();
    wr(C828, 1u);
    wr(CTX + 0x1Cu, ALT_VTX);
    wh(ALT_VTX + 0x14u, 7u);
    req(draw(MODEL) == MODEL, "cached vertex header wins");
    req(one("E3E8C")[1] == fb(8.75f) && nth("VTP", 0)[0] == ALT_VTX + 0x18u, "cached vertex header wins");

    for (uint32_t demo : {1u, 7u}) {
        fresh();
        appearance();
        wr(C828, 1u);
        s.visible = 0u;
        s.demo = demo;
        req(draw(MODEL) == MODEL, "false-demo model draws beyond the original frustum");
        req(count("DE2A4") == 1u && rw(C940) == 0u, "extra draw preserves the original false result");
        req(one("DE318")[5] == 1u, "extra draw publishes true while rendering, then restores false");
        req(count("PRE") == 0u && count("POST") == 0u, "extra demo draw suppresses custom callbacks");
        req(count("A9CAC") == 1u && count("DE318") == 1u && rw(MODEL_FIXTURE_DEMO_RENDER_ONLY) == 0u,
            "noncanonical demo truthiness, one reset, enclosing scope restored");
    }

    fresh();
    wr(C828, 1u); s.visible = 0u; s.demo = 1u;
    wr(PRE, 0x801015D0u); wr(PREARG, PA_ACTOR);
    req(draw(MODEL) == MODEL && count("DEMO_ACTOR") == 1u && count("DE2A4") == 1u,
        "generic actor preparation is retained for an extra demo draw");
    req(one("DEMO_ACTOR")[0] == PA_ACTOR && rw(C940) == 0u, "actual generic callback owner and result");

    fresh();
    wr(C828, 1u); s.visible = 0u; s.demo = 1u;
    s.resource = 0u;
    req(draw(0u) == 0u && count("DE2A4") == 0u && count("DE318") == 1u,
        "late resource failure still resets instead of drawing");
    req(rw(C940) == 0u && rw(MODEL_FIXTURE_DEMO_RENDER_ONLY) == 0u,
        "late failure restores the outer demo scope");

    // Ordinary (non-demo) false sphere: the original C1-7 policy publishes effective C940 = 1 before the pre-callback and
    // keeps it after the call; the callbacks and the graph run in their existing order.
    fresh();
    appearance();
    wr(C828, 1u);
    s.visible = 0u;
    s.demo = 0u;
    uint32_t c940_at_pre = 0xFFFFFFFFu;
    hook["PRE"] = [&c940_at_pre](const std::vector<uint32_t>&) {
        c940_at_pre = rw(C940);
    };
    req(draw(MODEL) == MODEL, "ordinary invisible model reaches the normal draw");
    req(c940_at_pre == 1u, "the pre-callback observes effective visibility 1");
    req(count("E3E8C") == 1u && count("A9CAC") == 1u, "one original sphere test and one demo query");
    order({"E3E8C", "A9CAC", "PRE", "DE2A4", "POST", "DE318"}, {"E3E8C", "A9CAC", "PRE", "DE2A4", "POST", "DE318"},
          "ordinary invisible draw preserves callback order");
    req(one("DE318")[5] == 1u, "effective visibility at reset entry");
    req(rw(C940) == 1u, "effective visibility 1 stays published after the root call returns");

    // Ordinary false sphere with a late missing resource: pre-callback and lookup keep their order; the lookup failure
    // still resets once, with effective C940 = 1 at the reset boundary (not proof of a successful draw).
    fresh();
    wr(C828, 1u);
    s.visible = 0u;
    s.demo = 0u;
    wf(CA20, 9.0f);
    wf(CA1C, 10.0f);
    wr(CA18, 0x111u);
    wr(PRE, CB_PRE);
    wr(PREARG, 0x5150u);
    s.resource = 0u;
    hook["PRE"] = [](const std::vector<uint32_t>&) {
        wr(CA18, 0x222u);
    };
    req(draw(0u) == 0u, "ordinary invisible late-resource failure resets once");
    order({"E3E8C", "A9CAC", "PRE", "D674C", "DE318"}, {"E3E8C", "A9CAC", "PRE", "D674C", "DE318"},
          "ordinary invisible late resource keeps the pre/lookup order");
    req(one("D674C")[0] == 0x222u && count("VTP") == 0u && count("DE318") == 1u && rw(BUF) == G0,
        "lookup sees the pre-callback ID; the failure skips later effects");
    req(one("DE318")[5] == 1u, "effective visibility 1 at the late-resource reset boundary");

    fresh();
    wr(C828, 1u);
    wf(CA20, 9.0f);
    wf(CA1C, 10.0f);
    wr(CA18, 0x111u);
    wr(PRE, CB_PRE);
    wr(PREARG, 0x5150u);
    s.resource = MODEL;
    hook["PRE"] = [](const std::vector<uint32_t>&) {
        wr(CA18, 0x222u);
    };
    req(draw(0u) == MODEL, "late resource returns the resolved model");
    req(one("E3E8C")[1] == fb(11.25f) && one("D674C")[0] == 0x222u && one("PRE")[0] == 0x5150u, "resource norms; lookup sees the fresh ID");
    order({"E3E8C", "PRE", "D674C"}, {"E3E8C", "PRE", "D674C"}, "no culling rerun after pre");

    fresh();
    s.resource = 0u;
    req(draw(0u) == 0u, "late resource failure resets once and skips later effects");
    req(count("VTP") == 0u && count("DE318") == 1u && rw(BUF) == G0, "late resource failure resets once and skips later effects");
}
// 3. Section caches, signed texture narrowing, colors and depth rows.
void c03_sections_colors() {
    fresh();
    draw(MODEL);
    req(rw(CTX + 0x18u) == MODEL + 0x200u && rw(CTX + 0x14u) == MODEL + 0x100u && rw(CTX + 0x1Cu) == MODEL + 0x400u &&
            rw(CTX + 0x28u) == 0u && rw(CTX + 0x30u) == 0u,
        "lazy section fill");

    fresh();
    wr(CTX + 0x14u, ALT_TEX);
    wh(ALT_TEX + 4u, 4u);
    wr(CTX + 0x28u, 0x12345678u);
    wr(CTX + 0x30u, OPT);
    wr(MODEL + 0x38u, 0x500u);
    draw(MODEL);
    prefix(ALT_TEX, 4u);
    req(rw(CTX + 0x14u) == ALT_TEX && rw(CTX + 0x28u) == 0u && rw(CTX + 0x30u) == OPT,
        "existing caches kept; zone rewritten; optional cached");

    fresh();
    wr(MODEL + 0x38u, 0x500u);
    wr(MODEL + 0x20u, 0x600u);
    draw(MODEL);
    req(rw(CTX + 0x30u) == MODEL + 0x500u && rw(CTX + 0x28u) == MODEL + 0x600u && count("dbzone1") == 1u,
        "optional and zone sections");
    // Second draw in the same frame without the zone section.
    wr(MODEL + 0x20u, 0u);
    wr(BUF, G0);
    ev.clear();
    draw(MODEL);
    req(rw(CTX + 0x28u) == 0u && count("dbzone1") == 0u, "zone rewritten null on the next draw");

    fresh();
    wh(MODEL + 8u, 0xFF00u);
    wh(MODEL - 0x100u + 4u, 0xFFFFu);
    draw(MODEL);
    req(rw(CTX + 0x14u) == MODEL - 0x100u, "signed texture offset -0x100");
    prefix(MODEL - 0x100u, 0xFFFFFFFFu);

    fresh();
    wr(COL + 12u, 128u);
    wr(ALPHA, 64u);
    draw(MODEL);
    prefix(MODEL + 0x100u, 2u, 0x0A141E00u, 0x28323C9Fu, rowtr(0));
    req(rw(COL + 12u) == 0u && rw(ALPHA) == 159u, "ordinary merge env64/prim128 -> 159; primitive alpha emitted 0");

    fresh();
    wr(C83C, 3u);
    wr(COL + 12u, 128u);
    wr(ALPHA, 64u);
    draw(MODEL);
    prefix(MODEL + 0x100u, 2u, 0x0A141E80u, 0x28323C40u, rowtr(0));
    req(rw(COL + 12u) == 128u && rw(ALPHA) == 64u, "color mode 3 keeps primitive alpha");

    fresh();
    wr(CA28, 1u);
    draw(MODEL);
    words(G0 + 64u, {0xD9FFFFFFu, 1u, 0xDB06000Cu, ph(rowop(1))}, "depth1 sets Z and selects opaque row 1");

    fresh();
    wr(CA28, 2u);
    wr(ALPHA, 64u);
    draw(MODEL);
    words(G0 + 64u, {0xD9FFFFFFu, 1u, 0xDB06000Cu, ph(rowtr(2))}, "higher row: 8-byte pair stride, translucent column");
}
// 4. Fade over the last 700 units.
void c04_fade() {
    struct F { uint32_t enable; float dist; int32_t alpha, expect; };
    for (F f : {F{1u, 650.0f, 257, 128}, F{1u, 650.0f, -257, -128}, F{1u, 300.0f, 257, 257}, F{0u, 650.0f, 257, 257}}) {
        fresh();
        wr(C834, f.enable);
        wf(C82C, 1000.0f);
        s.dist = f.dist;
        wr(ALPHA, uint32_t(f.alpha));
        draw(MODEL);
        req(nth("VTP")[1] == uint32_t(f.expect), "fade alpha at the next original boundary: " + std::to_string(f.expect));
        req(rw(G0 + 60u) == (0x28323C00u | (uint32_t(f.expect) & 255u)), "environment word uses the fade alpha");
    }
}
// 5. Seven animated slots with fresh cache reads; setup-list priority and reset mask.
void c05_animated_setup() {
    fresh();
    wb(CTX + 0x24u, 5u);
    s.db_ok = 0x45u;
    s.db_off[0] = 0x10;
    s.db_off[2] = -8;
    s.db_off[6] = 0x40;
    hook["DB9FC"] = [](const std::vector<uint32_t>& w) {
        if (w[1] == 1u) {
            wr(CTX + 0x14u, ALT_TEX);
            wh(ALT_TEX + 4u, 4u);
        }
        if (w[1] == 3u) {
            wb(CTX + 0x24u, 9u);
        }
    };
    draw(MODEL);
    req(count("DB9FC") == 7u, "seven slots");
    for (uint32_t i = 0; i < 7u; ++i) {
        const auto& w = nth("DB9FC", i);
        req(w[1] == i && w[0] == (i <= 3u ? 5u : 9u) && w[2] == w[0], "fresh cache byte and slot " + std::to_string(i));
    }
    words(G0 + 16u, {
        0xDB06003Cu, ph(MODEL + 0x118u + 0x10u),
        0xDB060034u, ph(ALT_TEX + 0x28u - 8u),
        0xDB060024u, ph(ALT_TEX + 0x28u + 0x40u),
        0xE7000000u},
        "slots 0/2/6 -> segments 15/13/9 with fresh payload and signed offsets");
    for (U2 t : {U2{0x182u, 0x80122DF0u}, U2{0x180u, 0x80122EB0u}, U2{0x100u, 0x80122F70u}}) {
        fresh();
        wh(MODEL + 10u, t.first);
        draw(MODEL);
        req(rw(C820) == t.second, "setup priority 2 -> 80 -> 100");
        words(G0 + 80u, {0xDE000000u, t.second + 0x80000000u, 0xDA380002u, MPOOL}, "setup list physical word");
        words(G0 + 104u, {0xD8380002u, 0x40u, 0xDE000000u, 0x80122DB0u - 0x80000000u, FILL}, "reset list after the pop (mask 386)");
    }
}
// 6. Look-at pair, eleven call words, writeback, wrap and fresh ring reads; flag20 cursor.
void lookat_setup(uint32_t z) {
    fresh();
    wh(MODEL + 10u, 0x24u);
    wr(CE40, LOOK + 992u);
    wr(CE40 + 4u, LOOK + 0x400u);
    wv(CE40 + 8u, 1, 2, 3);
    s.diff_set = true;
    s.diff[0] = fb(5.0f);
    s.diff[1] = fb(6.0f);
    s.diff[2] = z;
}
void c06_lookat() {
    lookat_setup(0u);
    draw(MODEL);
    const std::vector<uint32_t> expect = {MPOOL, LOOK + 992u, fb(1.0f), fb(2.0f), fb(3.0f), fb(5.0f), fb(6.0f), 0xBDCCCCCDu, 0u, 0x3F800000u, 0u};
    req(one("13C80") == expect, "all eleven look-at words");
    words(G0 + 80u, {0xDC08000Au, LOOK + 992u, 0xDC08030Au, LOOK + 1008u, 0xD2C54000u, 0xD2C54001u, 0xDA380002u, MPOOL},
        "look-at pair (virtual +16), then the flag20 command through the cursor");
    req(one("WB") == std::vector<uint32_t>{LOOK + 992u, 32u} && rw(CE40) == LOOK, "writeback32 and ring wrap");
    req(in_frame(one("D2C54")[0]) && one("D2C54")[1] == G0 + 96u, "flag20 receives the real Gfx** local");

    lookat_setup(0x80000000u);
    draw(MODEL);
    req(one("13C80")[7] == 0xBDCCCCCDu, "negative zero becomes -0.1");

    lookat_setup(fb(-2.0f));
    draw(MODEL);
    req(one("13C80")[7] == fb(-2.0f), "nonzero z kept");

    lookat_setup(0u);
    hook["WB"] = [](const std::vector<uint32_t>&) {
        wr(CE40, LOOK + 160u);
    };
    draw(MODEL);
    req(rw(CE40) == LOOK + 192u, "ring increment re-reads the current word");
}
// 7. Animation drop/retain/build, zones, and deform capture/bypass.
void deform_setup(uint32_t selector) {
    fresh();
    wr(CTX + 0x20u, ANIM);
    wr(MODEL + 0x18u, 0x40u);
    wr(MODEL + 0x28u, 0x800u);
    wr(MODEL + 0x38u, 0x500u);
    wr(C838, 1u);
    wb(CA11, selector);
}
void c07_animation() {
    fresh();
    wr(CTX + 0x20u, ANIM);
    draw(MODEL);
    req(rw(CTX + 0x20u) == 0u && count("B27E0") == 0u, "stale animation list dropped");

    fresh();
    wr(CTX + 0x20u, ANIM);
    wr(MODEL + 0x18u, 0x40u);
    draw(MODEL);
    req(rw(CTX + 0x20u) == ANIM && count("B27E0") == 0u, "cached animation list retained");

    fresh();
    wr(MODEL + 0x18u, 0x40u);
    wr(C840, 0x80ABCDE0u);
    s.anim_out = ANIM2;
    draw(MODEL);
    req(one("B27E0") == std::vector<uint32_t>{MODEL, 0u} && one("ADCD0") == std::vector<uint32_t>{C840, 0xB27E0000u} &&
        count("AE160") == 0u && rw(CTX + 0x20u) == ANIM2, "boneless build publishes fresh C840");

    fresh();
    wr(MODEL + 0x18u, 0x40u);
    wr(PRE, CB_PRE);
    s.anim_out = ANIM2;
    hook["PRE"] = [](const std::vector<uint32_t>&) {
        wr(C824, 3u);
    };
    draw(MODEL);
    req(one("B27E0")[1] == 3u && one("AE160") == std::vector<uint32_t>{C840, 0xB27E0000u, 3u} && count("ADCD0") == 0u &&
        rw(CTX + 0x20u) == ANIM2, "boned build uses C824 fresh after pre");

    fresh();
    wr(MODEL + 0x20u, 0x600u);
    hook["dbzone1"] = [](const std::vector<uint32_t>&) {
        wr(C848, 0x77u);
    };
    draw(MODEL);
    {
        const auto& z = one("dbzone1");
        req(z[0] == MODEL + 0x600u && z[1] == CE98 && z[2] == fb(1.25f) && in_frame(z[3]) && one("glzone2")[0] == 0x77u,
            "zone then glzone with fresh C848");
    }
    order({"dbzone1", "glzone2", "19CD4"}, {"dbzone1", "glzone2", "19CD4"}, "zone order");

    fresh();
    wr(MODEL + 0x20u, 0x600u);
    draw(MODEL);
    req(count("dbzone1") == 1u && count("glzone2") == 0u, "glzone bypass");

    deform_setup(0u);
    draw(MODEL);
    {
        const auto& d = one("dbanim1");
        req(count("dbanim0") == 0u && d[0] == MODEL + 0x800u && d[1] == MODEL + 0x400u && d[2] == ANIM && d[3] == MODEL + 0x500u, "entry1 arguments");
        req(in_frame(d[4]) && d[5] == G0 && d[6] == MODEL + 0x800u && d[7] == MODEL + 0x400u && d[8] == ANIM && d[9] == 1u && d[10] == 1u && d[11] == MODEL,
            "lexical capture published before the deform call");
        req(rw(CTX + 0x34u) == MODEL + 0x800u && one("DE2A4")[G_VALID] == 0u, "deform published; root begin consumed the capture");
    }

    deform_setup(2u);
    draw(MODEL);
    req(count("dbanim1") == 0u && one("dbanim0")[9] == 0u && one("dbanim0")[10] == 1u, "selector 2 takes entry0");

    deform_setup(0u);
    draw(MODEL);
    // Second draw in the same frame without the deform section.
    wr(MODEL + 0x28u, 0u);
    wr(BUF, G0);
    ev.clear();
    const uint32_t skinned = rw(KF_SKINNED);
    draw(MODEL);
    req(count("dbanim0") + count("dbanim1") == 0u && one("DE2A4")[G_VALID] == 0u && rw(KF_SKINNED) == skinned,
        "deform bypass never reuses an earlier draw's capture");

    deform_setup(0u);
    wr(CTX + 0x20u, 0u);
    wr(MODEL + 0x18u, 0u);
    draw(MODEL);
    req(count("dbanim0") + count("dbanim1") == 0u && one("DE2A4")[G_VALID] == 0u, "no-animation bypass");
}
// 8. Extra transform modes, Get/Apply ordering and fresh additional-rotation publication.
void c08_extra() {
    fresh();
    wr(XFORM, 1u);
    wv(XFORM + 4u, 0.5f, 1.5f, -2.0f);
    draw(MODEL);
    order({"19CD4", "19750", "mlMtxRotatePYR", "mlMtxGet", "mlMtxApply"},
        {"19CD4", "19750", "mlMtxRotatePYR", "mlMtxScale_xyz", "18C50", "mlMtxGet", "mlMtxApply"}, "extra transform order");
    req(one("mlMtxRotatePYR") == std::vector<uint32_t>{fb(0.5f), fb(1.5f), fb(-2.0f)} && one("DE2A4")[G_AROT] == XFORM + 4u,
        "rotate f12/f14/a2 and additional rotation");
    const auto& m = one("19750");
    req(in_frame(m[0]) && m[1] == ROT && m[2] == fb(1.25f) && m[3] == EXTRA && one("mlMtxGet")[0] == CE58 && one("mlMtxApply")[0] == MPOOL,
        "19750 scale in a2; Get/Apply targets");

    fresh();
    wr(XFORM, 2u);
    wv(XFORM + 4u, 2.0f, 3.0f, 4.0f);
    draw(MODEL);
    req(one("mlMtxScale_xyz") == std::vector<uint32_t>{fb(2.0f), fb(3.0f), fb(4.0f)} && one("DE2A4")[G_AROT] == 0u, "scale mode");

    fresh();
    wr(XFORM, 3u);
    draw(MODEL);
    req(one("18C50")[0] == XFORM + 0x10u && one("DE2A4")[G_AROT] == 0u, "matrix mode");

    fresh();
    draw(MODEL);
    req(count("mlMtxRotatePYR") + count("mlMtxScale_xyz") + count("18C50") == 0u, "default mode");

    fresh();
    wr(XFORM, 1u);
    hook["mlMtxGet"] = [](const std::vector<uint32_t>&) {
        wr(XFORM, 0u);
    };
    draw(MODEL);
    req(count("mlMtxRotatePYR") == 1u && one("DE2A4")[G_AROT] == 0u, "publication re-reads the mode after Get");

    fresh();
    wr(XFORM, 2u);
    hook["mlMtxApply"] = [](const std::vector<uint32_t>&) {
        wr(XFORM, 1u);
    };
    draw(MODEL);
    req(count("mlMtxScale_xyz") == 1u && one("DE2A4")[G_AROT] == XFORM + 4u, "publication sees a mode changed by Apply");
}
// 9. Bit40 cache miss/hit, physical matrix word, segments 5/6 and the actual E4640 restores: original matrix, saved
//    WORLD policy, saved float list and the invalid-saved fallback. The normal path has no policy.
// camera_float.h: a production's float block keeps its command list at TOOIE_CAMERA_FLOAT_COMMANDS (128).
constexpr uint32_t CAM_FLOATS = 0x80232000u;        // synthetic saved-production float block address
constexpr uint32_t CAM_FLOAT_COMMANDS = 128u;
void c09_bit40() {
    fresh();
    wh(MODEL + 10u, 0x42u);
    wr(MODEL + 0x18u, 0x40u);
    wr(CTX + 0x20u, ANIM);
    draw(MODEL);
    words(G0 + 80u, {
        0xDE000000u, 0x00122DF0u,                // setup list
        0xDA380005u, MPOOL + 0x80000000u,        // physical projection MUL
        0xDB060014u, ph(MPOOL + 128u),           // segment 5
        0xDB060018u, ph(0x80122DF0u),            // segment 6
        0xDE2A4001u, MODEL + 0x40u,              // graph sentinel
        0xDA380007u, CAM_MATRIX + 0x80000000u,   // E4640 matrix LOAD
        0xDE000000u, 0x00122DB0u,                // reset list
        FILL},
        "bit40: physical projection MUL, segments 5/6, E4640 restore, reset list");
    req(one("AE598") == std::vector<uint32_t>{ANIM, BUF + 4u, BUF, MPOOL + 64u} && rw(BUF + 4u) == MPOOL + 256u && rw(CTX + 0x38u) == MPOOL + 128u,
        "AE598 cursor and cache = pre-call cursor + 64");
    req(!stream_has(G0, G0 + 200u, 0xD8380002u) && !stream_has(G0, G0 + 200u, 0x6400000Cu) && rw(BKW(root_depth)) == 0u,
        "no modelview pop; inactive camera has no policy; join closed the root");
    req(nth("VTP", 3)[0] == MPOOL + 128u && nth("VTP", 4)[0] == 0x80122DF0u, "segments 5/6 VTP");

    fresh();
    wh(MODEL + 10u, 0x40u);
    wr(CTX + 0x38u, MPOOL + 0x1000u);
    draw(MODEL);
    req(count("AE598") == 0u && rw(BUF + 4u) == MPOOL + 64u, "cache hit skips AE598");
    words(G0 + 88u, {0xDB060014u, ph(MPOOL + 0x1000u)}, "cached segment 5");

    fresh();
    wh(MODEL + 10u, 0x40u);
    wr(D508, 1u);
    draw(MODEL);
    words(G0 + 104u, {0xDE000000u, 0x08000000u}, "redirected E4640 segment list");

    fresh();
    camera();
    saved_world();
    wh(MODEL + 10u, 0x40u);
    draw(MODEL);
    words(G0 + 80u, {0x6400000Cu, 0u, 0x00000002u, 0u, 0xDA380005u, MPOOL + 0x80000000u},
          "unowned bit40 policy IGNORE immediately before DA380005");
    words(G0 + 112u, {0xDE2A4001u, MODEL + 0x40u, 0x6400000Cu, CAM_ID, 0x02008AAAu, 0u, 0xDA380007u, CAM_MATRIX + 0x80000000u},
          "E4640 restores the saved WORLD production");

    // Valid saved production whose reserved0 is its float block: the actual E4640 calls the block's command list
    // (block + 128, physical) in place of the matrix LOAD, before the actual common root_join.
    fresh();
    camera();
    saved_world();
    wr(SAV(reserved0), CAM_FLOATS);
    wh(MODEL + 10u, 0x40u);
    draw(MODEL);
    words(G0 + 112u, {
        0xDE2A4001u, MODEL + 0x40u,
        0x6400000Cu, CAM_ID, 0x02008AAAu, 0u,
        0xDE000000u, CAM_FLOATS + CAM_FLOAT_COMMANDS + 0x80000000u,
        FILL},
        "E4640 restores the saved WORLD policy, then calls the saved float list");
    req(!stream_has(G0, G0 + 200u, 0xDA380007u), "a valid float block replaces the matrix LOAD");
    {
        const auto& reset = one("DE318");
        req(rw(BUF) == G0 + 144u && reset[0] == G0 + 144u && reset[3] == 0u,
            "the float-list call is E4640's last command; the actual root_join then closed the root");
    }

    // Invalid saved production (valid 0) with the same float block: ID0/IGNORE and the original matrix LOAD.
    fresh();
    camera();
    saved_world();
    wr(SAV(reserved0), CAM_FLOATS);
    wr(SAV(valid), 0u);
    wh(MODEL + 10u, 0x40u);
    draw(MODEL);
    words(G0 + 112u, {
        0xDE2A4001u, MODEL + 0x40u,
        0x6400000Cu, 0u, 0x00000002u, 0u,
        0xDA380007u, CAM_MATRIX + 0x80000000u,
        FILL},
        "invalid saved production: ID0/IGNORE and the original matrix LOAD");
    req(!stream_has(G0, G0 + 200u, 0xDE000000u), "an invalid saved production never calls its float block");

    fresh();
    camera();
    draw(MODEL);
    req(!stream_has(G0, G0 + 200u, 0x6400000Cu) && rw(CTL(main_begin)) == GPOOL, "normal path does not invoke the bit40 policy");
}
// 10. Owner priority: menu/UI mirror and cut, unrelated ID0; actual actor palette acceptance and refusal.
void menu_draw(uint32_t id, uint32_t skip) {
    fresh();
    camera();
    wh(MODEL + 10u, 0x40u);
    // Declared incoming menu/UI owner.
    wr(OWN(kind), TOOIE_BK_OWNER_MENU);
    wr(OWN(id), id);
    wr(BKW(cur_drawn_model_transform_id), id);
    wr(BKW(cur_drawn_model_skip_interpolation), skip);
    draw(MODEL);
}
void c10_owner() {
    menu_draw(0x30000200u, 0u);
    words(G0 + 80u, {0x6400000Cu, 0x30080200u, 0x02008AAAu, 0u, 0xDA380005u}, "menu bit40 mirror WORLD");

    menu_draw(0x30000200u, 1u);
    words(G0 + 80u, {0x6400000Cu, 0x30080200u, 0x00000002u, 0u}, "menu cut keeps its ID with IGNORE");

    menu_draw(0x30100000u, 0u);
    words(G0 + 80u, {0x6400000Cu, 0x30180000u, 0x02008AAAu, 0u}, "UI model mirror");

    menu_draw(0x30000210u, 0u);
    words(G0 + 80u, {0x6400000Cu, 0u, 0x00000002u, 0u}, "unaligned transition-mask ID: ID0/IGNORE");
}
void c10_palette() {
    // Fallback: no matched BK actor owner, so the palette pays its own Enable and group.
    fresh();
    palette_seed();
    draw(PA_MODEL);
    const uint32_t at = G0 + 80u;
    const uint32_t pid = rw(at + 28u);
    req((pid >> 28) == 9u && rw(ACW(admitted)) == TOOIE_BRIDGE_PALETTE_ADMITTED && rw(ACW(open_group)) == 1u &&
            rw(ACW(gfx_begin)) == at,
        "actual palette admission on the DE498 local cursor");
    words(at, {
        0xE0525464u, 0x10000064u,                    // palette Enable
        0x6400000Cu, pid + 1u, 0x02010AA9u, 0u,      // palette group (ID + leaf role)
        0x6400000Cu, pid, 0x02008AAAu, 0u,           // bit40 projection policy
        0xDA380005u, MPOOL + 0x80000000u,
        0xDB060014u, ph(MPOOL + 128u),
        0xDE2A4001u, PA_MODEL + 0x100u,
        0x6400000Cu, CAM_ID, 0x02008AAAu, 0u,        // E4640 saved WORLD policy
        0xDA380007u, CAM_MATRIX + 0x80000000u,
        FILL},
        "palette 24-byte prefix kept, projection group after it, E4640 restore");
    req(one("PRE")[0] == PA_ACTOR && count("AE080") >= 1u && rw(BUF) == at + 88u, "staged pre word and actual pose join");
    gcall(candidate::tooie_actor_palette_end, BUF);
    words(at + 88u, {0x6400000Du, 0x00000001u, FILL}, "palette_end appends exactly gEXPopMatrixGroup(MODELVIEW)");
    req(rw(BUF) == at + 96u && rw(ACW(admitted)) == 2u && rw(ACW(open_group)) == 0u && !rw(BRW(active)) && !rw(BRW(poisoned)),
        "actual palette_end closes only its paid group after DE498");

    // Matched incoming BK actor owner (palette_bk_owned): kind ACTOR with the staged palette birth/view/phase and a
    // nonzero owner ID equal to the current draw ID. Declared like the menu/UI owner; no actor producer runs.
    fresh();
    palette_seed();
    {
        constexpr uint32_t ACTOR_OWNER_ID = 0x10000100u;
        wr(OWN(kind), TOOIE_BK_OWNER_ACTOR);
        wr(OWN(birth), rw(ACW(birth)));
        wr(OWN(view), rw(ACW(view)));
        wr(OWN(phase), rw(ACW(phase)));
        wr(OWN(id), ACTOR_OWNER_ID);
        wr(BKW(cur_drawn_model_transform_id), ACTOR_OWNER_ID);
        draw(PA_MODEL);
        req(rw(ACW(admitted)) == TOOIE_BRIDGE_PALETTE_ADMITTED && rw(ACW(open_group)) == 2u && rw(ACW(gfx_begin)) == at &&
                rw(BRW(active)) == 1u,
            "matched BK actor owner: actual begin admits open_group 2 on the DE498 local cursor");
        words(at, {0x6400000Cu, pid, 0x02008AAAu, 0u, 0xDA380005u, MPOOL + 0x80000000u, 0xDB060014u, ph(MPOOL + 128u)},
              "matched owner keeps the projection ID with no palette Enable/MODELVIEW group before it");
        const uint32_t end = rw(BUF);
        req(!stream_has(G0, end, 0xE0525464u) && stream_has(G0, end, 0xDE2A4001u) && stream_has(G0, end, 0xDA380007u),
            "no palette Enable anywhere; graph sentinel and E4640 restore present");
        req(one("PRE")[0] == PA_ACTOR && count("AE080") >= 1u && rw(end) == FILL, "same staged pre word and actual pose join");
        gcall(candidate::tooie_actor_palette_end, BUF);
        req(rw(BUF) == end && rw(end) == FILL, "matched-owner palette_end appends no group pop");
        req(rw(ACW(admitted)) == 2u && rw(ACW(open_group)) == 0u && !rw(BRW(active)) && !rw(BRW(poisoned)),
            "matched-owner palette_end retires the scope without a binding fault");
    }

    // Override refusal.
    fresh();
    palette_seed();
    wr(POST, CB_POST);
    draw(PA_MODEL);
    words(G0 + 80u, {0x6400000Cu, 0u, 0x00000002u, 0u, 0xDA380005u}, "refused palette: ID0/IGNORE");
    req(rw(BRW(silo_last_reason)) == TOOIE_BRIDGE_OVERRIDE && rw(ACW(admitted)) == 0u && count("POST") == 1u, "real override refusal");
    {
        const uint32_t end = rw(BUF);
        gcall(candidate::tooie_actor_palette_end, BUF);
        req(rw(BUF) == end, "palette_end owes nothing after refusal");
    }

    // Unsafe owed close.
    fresh();
    palette_seed();
    draw(PA_MODEL);
    wr(ACW(gfx_base), GPOOL + 8u);
    bool stopped = false;
    try {
        gcall(candidate::tooie_actor_palette_end, BUF);
    } catch (const Stop& e) {
        stopped = e.site == 2u;
    }
    req(stopped && rw(BRW(poisoned)) == 1u, "unsafe owed close reaches the typed required stop");
}
// 11. Camera refusal, inclusive allowance, redirected fills, prelatched/capacity reserve.
void cam_base() {
    fresh();
    camera();
    wh(MODEL + 10u, 0x40u);
}
void c11_camera() {
    cam_base();
    wr(CTL(active), 0u);
    draw(MODEL);
    req(rw(G0 + 80u) == 0xDA380005u && !rw(CTL(latch)), "inactive camera: no policy");
    for (uint32_t reason : {0x55u, 0u}) {
        cam_base();
        wr(CTL(main_end), G0 + 72u);
        wr(CDIAG(first_reason), reason);
        const uint32_t refusals = rw(CDIAG(refusals));
        draw(MODEL);
        req(rw(CTL(latch)) == 1u && rw(CDIAG(refusals)) == refusals + 1u && rw(CDIAG(first_reason)) == (reason ? reason : 0x102u),
            "cursor past MAIN refuses and keeps an existing first reason");
        req(rw(G0 + 80u) == 0xDA380005u && count("DE2A4") == 1u, "refusal keeps the original graph");
    }
    {
        cam_base();
        wr(CTL(main_end), G0 + 80u);
        const uint32_t refusals = rw(CDIAG(refusals));
        draw(MODEL);
        req(rw(CDIAG(refusals)) == refusals && rw(CTL(latch)) == 1u && rw(G0 + 80u) == 0xDA380005u,
            "inclusive MAIN end admits; no room latches without a group");
    }

    cam_base();
    wr(CTL(main_extra), 0u);
    draw(MODEL);
    req(rw(CTL(latch)) == 1u && rw(G0 + 80u) == 0xDA380005u, "unpaid MAIN Enable refuses");
    for (uint32_t fill_epoch : {1u, 2u}) {
        cam_base();
        wr(D508, 1u);
        wr(FIL(0, base), GPOOL);
        wr(FIL(0, end), GPOOL + 0x10000u);
        wr(FIL(0, valid), 1u);
        wr(FIL(0, epoch), fill_epoch);
        wr(FIL(0, extra), 8u);
        draw(MODEL);
        if (fill_epoch == 1u) {
            words(G0 + 80u, {0x6400000Cu, 0u, 0x00000002u, 0u, 0xDA380005u}, "redirected fill: unpaid token gives ID0/IGNORE");
            req(rw(FIL(0, extra)) == 24u && !rw(CTL(latch)), "fill ledger paid");
            words(G0 + 120u, {0xDE000000u, 0x08000000u}, "redirected E4640");
        } else {
            req(rw(CTL(latch)) == 1u && rw(G0 + 80u) == 0xDA380005u, "fill of another epoch refuses");
        }
    }
    for (uint32_t capacity : {0u, 1u}) {
        cam_base();
        if (capacity) {
            wr(CTL(main_extra), TOOIE_CAMERA_EXTRA_BYTES - 24u);
        } else {
            wr(CTL(latch), 1u);
        }
        const uint32_t extra = rw(CTL(main_extra));
        draw(MODEL);
        words(G0 + 80u, {0x6400000Cu, 0u, 0x00000002u, 0u, 0xDA380005u}, "latched/capacity fallback writes the one reserve group");
        req(rw(CTL(main_reserve)) == 1u && rw(CTL(main_extra)) == extra + 16u && rw(CTL(latch)) == 1u && count("DE2A4") == 1u,
            "reserve paid once; the graph still runs");
        words(G0 + 112u, {0xDE2A4001u, MODEL + 0x40u, 0xDA380007u, CAM_MATRIX + 0x80000000u, FILL}, "no second reserve at E4640; untouched sentinel");
    }
}
// 12. Real segment-1 re-read, float rerun, golden velocity, redirect refusal.
// gEXSetVertexSegment (rt64_extended_gbi.h) is four words: 64000031, enabled | element << 1, data, base.
// POSITION off/on = 0/1, VELOCITY off/on = 2/3.
constexpr uint32_t VSEG = 0x64000031u;
constexpr uint32_t VSEG_POSITION_OFF = 0u, VSEG_POSITION_ON = 1u, VSEG_VELOCITY_OFF = 2u, VSEG_VELOCITY_ON = 3u;
void c12_float() {
    fresh();
    float_model();
    const uint32_t skinned = rw(KF_SKINNED);
    draw(MODEL);
    req(count("dbanim0") == 1u && rw(KF_SKINNED) == skinned + 1u && posf(0) == 14.0f && posf(1) == 25.0f && posf(2) == 36.0f,
        "actual float rerun (4,5,6) under identity+(10,20,30)");
    words(G0 + 96u, {VSEG, VSEG_POSITION_ON, float_positions(), MODEL + 0x418u}, "POSITION enabled at the original base");
    words(G0 + 112u, {VSEG, VSEG_VELOCITY_OFF, 0u, 0u}, "no first-frame velocity");
    words(G0 + 128u, {0xDE2A4001u, MODEL + 0x40u, 0xDA380007u, CAM_MATRIX + 0x80000000u}, "graph sentinel, then E4640");
    words(G0 + 144u, {VSEG, VSEG_POSITION_OFF, 0u, 0u, VSEG, VSEG_VELOCITY_OFF, 0u, 0u, FILL},
          "join closes both float segments after E4640");

    next_frame();
    wr(BKW(cur_drawn_model_transform_id), 0x50000100u);
    wh(MODEL + 0x80Au, 5u);
    const uint32_t velocities = rw(KF_VELOCITIES);
    draw(MODEL);
    req(rw(KF_VELOCITIES) == velocities + 1u && bf(rw(KF_VEL)) == 1.0f && bf(rw(KF_VEL + 4u)) == 0.0f && bf(rw(KF_VEL + 8u)) == 0.0f,
        "explicit golden velocity (1,0,0)");
    words(G0 + 96u, {VSEG, VSEG_POSITION_ON, float_positions(), MODEL + 0x418u}, "POSITION enabled on the second frame");
    words(G0 + 112u, {VSEG, VSEG_VELOCITY_ON, KF_VEL, MODEL + 0x418u}, "VELOCITY enabled with the golden buffer");
    words(G0 + 144u, {VSEG, VSEG_POSITION_OFF, 0u, 0u, VSEG, VSEG_VELOCITY_OFF, 0u, 0u, FILL},
          "join closes both float segments on the second frame");

    next_frame();
    wr(BKW(cur_drawn_model_transform_id), 0x50000100u);
    const uint32_t redirected = rw(KF_REDIRECTED);
    const uint32_t again = rw(KF_SKINNED);
    hook["dbanim0"] = [](const std::vector<uint32_t>& w) {
        wr(w[5] + 4u, 0x00ABC000u);
    };
    draw(MODEL);
    req(rw(KF_REDIRECTED) == redirected + 1u && rw(KF_SKINNED) == again && rw(G0 + 4u) == 0x00ABC000u && rw(G0 + 96u) == 0xDE2A4001u,
        "redirected segment 1 publishes no stale floats");
}
// 13. Mutable pre/appearance/post callbacks through the real dynamic loads.
void c13_callbacks() {
    const std::initializer_list<const char*> phases = {"PRE", "EF70", "BEGIN0", "BEGIN1", "DE2A4", "END0", "END1", "F270", "POST", "DE318"};

    // The first configuration also runs as an ORDINARY false-sphere draw (C828 on, sphere 0, demo 0): the original CF=true
    // policy admits the draw and the same actual callback mutations, order, arguments and geometry feed hold.
    for (bool ordinary_false : {false, true}) {
        fresh();
        appearance();
        if (ordinary_false) {
            wr(C828, 1u);
            s.visible = 0u;
            s.demo = 0u;
        }
        hook["BEGIN0"] = [](const std::vector<uint32_t>&) {
            wb(CA11, 1u);
            wr(MODEL + 4u, 0x60u);
            wr(COL, 0x77u);
        };
        hook["DE2A4"] = [](const std::vector<uint32_t>&) {
            wb(CA11, 0u);
        };
        draw(MODEL);
        order({"PRE", "EF70", "BEGIN0", "DE2A4", "END0", "F270", "POST", "DE318"}, phases, "callback/finalizer order");
        req(one("PRE")[0] == 0xAAAA0001u && one("POST")[0] == 0xBBBB0002u && one("EF70") == std::vector<uint32_t>{CTX, 0u, 0u, CE98} &&
            one("BEGIN0") == std::vector<uint32_t>{CTX, 0x11112222u, 0x33334444u, CE98}, "callback argument words");
        req(one("DE2A4")[G_CEC4] == GEO1 && one("DE2A4")[G_GEO] == MODEL + 0x60u && rw(CEC4) == 0u && rw(G0 + 52u) == 0x0A141E00u,
            "begin's selector feeds geometry; late geometry offset; emitted colors stay");
        req(!ordinary_false || (count("E3E8C") == 1u && count("A9CAC") == 1u && one("DE318")[5] == 1u),
            "ordinary false sphere: one sphere test, one demo query, effective visibility 1 at reset entry");
    }

    fresh();
    appearance();
    hook["BEGIN0"] = [](const std::vector<uint32_t>&) {
        wr(C838, 0u);
    };
    draw(MODEL);
    req(count("END0") + count("END1") == 0u && rw(CEC4) == GEO0, "mode change inside begin: publication kept, no end, no clear");

    fresh();
    appearance();
    wr(C838, 0u);
    hook["PRE"] = [](const std::vector<uint32_t>&) {
        wr(C838, 1u);
    };
    draw(MODEL);
    req(count("BEGIN0") == 1u && count("END0") == 1u, "mode set by pre is read late");
}
// 14. One controlled nested DE498; root overflow 8->9->10.
uint32_t nested_ret = 0, nested_roots = 0;
// One-level nested draws distinguish the completed outer result from the child's publication.
// Only the fixture's relative-position/predicate script is restored; guest globals and CTX are never restored here.
void c14_completion_result() {
    struct Case {
        const char* label;
        uint32_t sphere, enabled, initial_demo, completion_demo;
        bool reject_child;
        uint32_t child_sphere, outer_result, final_result, demo_queries;
    };
    const Case cases[] = {
        {"nested reject ordinary sphere1", 1, 1, 0, 0, true, 1, 1, 1, 0},
        {"nested reject demo1 sphere1", 1, 1, 1, 1, true, 1, 1, 1, 0},
        {"nested reject demo7 sphere1", 1, 1, 7, 7, true, 1, 1, 1, 0},
        {"nested reject ordinary sphere2", 2, 1, 0, 0, true, 1, 2, 2, 0},
        {"nested reject demo1 sphere2", 2, 1, 1, 1, true, 1, 2, 2, 0},
        {"nested reject demo7 sphere2", 2, 1, 7, 7, true, 1, 2, 2, 0},
        {"nested reject ordinary false sphere", 0, 1, 0, 0, true, 1, 1, 1, 1},
        {"nested reject disabled frustum", 0, 0, 0, 0, true, 1, 1, 1, 0},
        {"outer2 child1 ordinary mismatch", 2, 1, 0, 0, false, 1, 2, 2, 0},
        {"outer1 child2 ordinary mismatch", 1, 1, 0, 0, false, 2, 1, 1, 0},
        {"outer2 child1 demo mismatch", 2, 1, 7, 7, false, 1, 2, 2, 0},
        {"equal noncanonical result short circuit", 2, 1, 7, 7, false, 2, 2, 2, 0},
        {"completion flips ordinary to demo", 1, 1, 0, 7, true, 1, 1, 1, 0},
        {"completion flips demo to ordinary", 2, 1, 7, 0, true, 1, 2, 2, 0},
    };
    for (const Case& k : cases) {
        fresh();
        wr(C828, k.enabled);
        s.visible = k.sphere;
        s.demo = k.initial_demo;
        uint32_t child_return = 0xffffffffu;
        hook["DE2A4"] = [&](const std::vector<uint32_t>& w) {
            if (w[G_GEO] != MODEL + 0x40u) return;
            req(rw(C940) == k.outer_result && rw(BKW(root_depth)) == 1u, k.label);
            const bool old_diff_set = s.diff_set;
            const uint32_t old_x = s.diff[0], old_y = s.diff[1], old_z = s.diff[2];
            const uint32_t old_visible = s.visible;
            const uint32_t outer_position = rw(CTX + 4u);
            if (k.reject_child) {
                s.diff_set = true;
                s.diff[0] = 0u; s.diff[1] = 0xC6EA6001u; s.diff[2] = 0u;
            } else {
                s.visible = k.child_sphere;
            }
            child_return = nested(MODEL2);
            s.diff_set = old_diff_set;
            s.diff[0] = old_x; s.diff[1] = old_y; s.diff[2] = old_z;
            s.visible = old_visible;
            req(child_return == (k.reject_child ? 0u : MODEL2) && rw(BKW(root_depth)) == 1u, k.label);
            req(rw(C940) == (k.reject_child ? 0u : k.child_sphere), k.label);
            if (k.reject_child) req(rw(CTX + 4u) == outer_position, "early child never publishes a new CTX position");
            // Mode changes here cannot retroactively change the outer draw's saved result.
            s.demo = k.completion_demo;
        };
        req(draw(MODEL) == MODEL && child_return != 0xffffffffu, k.label);
        req(rw(C940) == k.final_result && count("A9CAC") == k.demo_queries, k.label);
        req(count("DE318") == 2u && count("DE2A4") == (k.reject_child ? 1u : 2u) &&
            rw(BKW(root_depth)) == 0u, k.label);
        req(count("E3E8C") == (k.enabled ? (k.reject_child ? 1u : 2u) : 0u), k.label);
        const uint32_t child_result = k.reject_child ? 0u : k.child_sphere;
        req(nth("DE318", 0)[5] == child_result && nth("DE318", 1)[5] == child_result,
            "both reset-entry observations precede outer completion publication");
        if (!k.reject_child) {
            req(rw(CTX + 4u) == nth("DE2A4", 1)[G_POS], "tail does not restore nested CTX publication");
        }
        req(!ev.empty() && ev.back().n == "DE318", "no completion-time mode query");
    }
}
void c14_demo_scope() {
    for (bool early : {false, true}) {
        fresh(); appearance(); wr(C828, 1u); s.visible = 0u; s.demo = 1u;
        hook["DE2A4"] = [&](const std::vector<uint32_t>& w) {
            if (w[G_GEO] != MODEL + 0x40u) return;
            req(rw(MODEL_FIXTURE_DEMO_RENDER_ONLY) == 1u && rw(C940) == 1u,
                "outer extra demo draw is render-visible while gameplay is suppressed");
            s.visible = 1u;
            if (early) { s.diff_set = true; s.diff[1] = 0xC6EA6001u; }
            req(nested(MODEL2) == (early ? 0u : MODEL2), "nested extra demo draw/reject result");
            req(rw(MODEL_FIXTURE_DEMO_RENDER_ONLY) == 1u, "nested return retains outer suppression");
            s.diff_set = false;
        };
        req(draw(MODEL) == MODEL && rw(C940) == 0u, "outer false result survives nested work");
        req(count("PRE") == 0u && count("POST") == 0u, "neither nested nor outer custom callbacks run");
        req(rw(MODEL_FIXTURE_DEMO_RENDER_ONLY) == 0u && rw(BKW(root_depth)) == 0u,
            "both scopes close after normal completion");
    }
}
void c14_nested() {
    c14_completion_result();
    c14_demo_scope();
    fresh();
    nested_ret = 0;
    nested_roots = 0;
    hook["DE2A4"] = [](const std::vector<uint32_t>& w) {
        if (w[G_GEO] == MODEL + 0x40u) {
            nested_ret = nested(MODEL2);
            nested_roots = rw(BKW(root_depth));
        }
    };
    req(draw(MODEL) == MODEL && nested_ret == MODEL2 && nested_roots == 1u && rw(BKW(root_depth)) == 0u,
        "one controlled nested DE498 restores the outer root traversal");
    const auto& outer = nth("DE2A4", 0);
    const auto& inner = nth("DE2A4", 1);
    req(outer[G_ROOTS] == 1u && inner[G_ROOTS] == 2u && outer[G_KEY] != inner[G_KEY] && in_frame(outer[G_KEY]), "distinct lexical cursor keys");
    req(count("DE318") == 2u && nth("DE318", 1)[6] == inner[G_POS] && inner[G_POS] != outer[G_POS],
        "global context alias stays the nested publication (no fabricated restore)");
    words(G0 + 80u, {0xDA380002u, MPOOL, 0xDE2A4001u, MODEL + 0x40u, 0xDB060004u}, "outer graph sentinel then nested commands");
    words(G0 + 176u, {0xDA380002u, MPOOL + 64u, 0xDE2A4002u, MODEL2 + 0x40u, 0xD8380002u, 0x40u, 0xD8380002u, 0x40u, FILL}, "nested pop then outer pop");

    fresh();
    nested_ret = 0;
    constexpr uint32_t SLOT = 0x80700000u;
    wr(SLOT, 0x80710000u);
    for (int i = 0; i < 8; ++i) {
        gcall(candidate::tooie_bk_root_begin, BUF, SLOT, MODEL2);
    }
    req(rw(BKW(root_depth)) == 8u, "eight bounded root slots");
    const uint32_t overflow = rw(DIAG(root_overflow));
    hook["DE2A4"] = [](const std::vector<uint32_t>& w) {
        if (w[G_GEO] == MODEL + 0x40u) {
            nested_ret = nested(MODEL2);
        }
    };
    req(draw(MODEL) == MODEL && nested_ret == MODEL2 && rw(DIAG(root_overflow)) == overflow + 2u && rw(BKW(root_depth)) == 8u,
        "depth 8->9->10 overflow keeps original draws");
    req(stream_has(G0, G0 + 256u, 0xD8380002u) && count("DE2A4") == 2u, "original pops and graphs remain");
    for (int i = 0; i < 8; ++i) {
        gcall(candidate::tooie_bk_root_end, BUF);
    }
    req(rw(BKW(root_depth)) == 0u, "actual root_end closes the seeded frames");
}
// 15. Graph flips bit40/setup bits: fresh flag reads choose restore vs pop; join diagnostics.
void c15_flags() {
    fresh();
    uint32_t late = rw(DIAG(late_closes));
    hook["DE2A4"] = [](const std::vector<uint32_t>&) {
        wh(MODEL + 10u, 0x40u);
    };
    draw(MODEL);
    words(G0 + 80u, {0xDA380002u, MPOOL, 0xDE2A4001u, MODEL + 0x40u, 0xDA380007u, CAM_MATRIX + 0x80000000u, FILL},
        "graph-set bit40 takes E4640 instead of the pop");
    req(rw(DIAG(late_closes)) == late + 1u && rw(BKW(root_depth)) == 1u, "join reports the top-frame seam diagnostic and leaves the root open");

    fresh();
    late = rw(DIAG(late_closes));
    wh(MODEL + 10u, 0x40u);
    hook["DE2A4"] = [](const std::vector<uint32_t>&) {
        wh(MODEL + 10u, 0u);
    };
    draw(MODEL);
    words(G0 + 96u, {0xDE2A4001u, MODEL + 0x40u, 0xD8380002u, 0x40u, FILL}, "graph-cleared bit40 pops and ends");
    req(rw(BKW(root_depth)) == 0u && rw(DIAG(late_closes)) == late && !stream_has(G0, G0 + 200u, 0xDA380007u), "normal close; join returns");

    fresh();
    hook["DE2A4"] = [](const std::vector<uint32_t>&) {
        wh(MODEL + 10u, 2u);
    };
    draw(MODEL);
    words(G0 + 96u, {0xD8380002u, 0x40u, 0xDE000000u, 0x00122DB0u, FILL}, "graph-set setup bit emits the reset list");
}
// 16 (and 10 shadow): two frames with an actual shadow scope, DE448 and branch submission; kept-ID skip, then recovery.
void c16_shadow_frames() {
    fresh();
    s.view = 1u;
    s.phase = 5u;
    wh(MODEL + 10u, 0x40u);
    // Receiver: slot 7 descriptor, birth 5, alive bit.
    wr(RCV, DESCR + 7u * 0x30u);
    wr(BRW(births) + 28u, 5u);
    wb(ALIVE, 0x01u);
    wh(RCV + 0x76u, 3u << 7);
    const uint32_t projection = sid(3u, 0u, 2u, 1u, 5u);
    for (uint32_t f = 0; f < 2u; ++f) {
        if (f) {
            gcall(candidate::tooie_bk_branch_submitted);
            next_frame();
        }
        camera();
        gcall(candidate::tooie_bk_shadow_route, 0u, 0u);
        gcall(candidate::tooie_bk_shadow_begin, RCV, FRAME_A, 0u);
        const uint32_t token = gcall(candidate::tooie_bk_de448_begin, POS, MODEL);
        req(rw(SHW(projection)) == projection && rw(SHW(projection_open)) == 1u && rw(BKW(draw_depth)) == 1u,
            "actual shadow scope owns this draw");
        const uint32_t declined = rw(BKW(shadow_declined));
        draw(MODEL);
        words(G0 + 80u, {0x6400000Cu, projection, f ? 0x0201154Au : 0x00000002u, 0u, 0xDA380005u},
              f ? "same ID recovers the shadow policy" : "first sight snaps: kept ID with IGNORE");
        req(rw(BKW(shadow_declined)) == declined + 1u, "unsupported branch preflight declines (no admitted grammar)");
        gcall(candidate::tooie_bk_de448_end, token, BUF);
        gcall(candidate::tooie_bk_shadow_end, FRAME_A);
        req(rw(OWN(kind)) == TOOIE_BK_OWNER_NONE && !rw(SHW(projection_open)) && !rw(BKW(draw_depth)) && !rw(BKW(root_depth)),
            "scope and draw closed by actual helpers");
    }
    req(rw(BKW(branch_commits)) >= 1u, "actual branch submission between the frames");
}
// 16b. Supported visible-branch continuity through the actual full DE498 (tooie_bk_shadow_project).
// Reference DATA only (admitted_shadow_graph, tests/baseline_bk_shadow_test.cpp): canonical handler table0 and one
// type-12 two-choice selector, control index 1, over two type-24 leaves at the geometry offset. Appearance stays mode 0
// (!= 1) with installed leaf 0, which the supplied tooie_bk_branch_appearance predicate accepts; no appearance record or
// callback is installed and the closed callback map is unchanged. The graph remains the DE2A4 sentinel double.
constexpr uint32_t SELECT_TABLE = 0x8012306Cu;       // TOOIE_BK_SELECT_TABLE
constexpr uint32_t SELECT_TABLE_PTR = 0x8012CF8Cu;   // D_8012CF8C
constexpr uint32_t SELECT_CONTROL1 = 0x8012C854u;    // D_8012C850[1]
constexpr uint32_t BR_ID = uint32_t(offsetof(TooieBkBranch, id));
constexpr uint32_t BR_STAGED_VALID = uint32_t(offsetof(TooieBkBranch, staged_valid));
constexpr uint32_t BR_COMMITTED_VALID = uint32_t(offsetof(TooieBkBranch, committed_valid));
constexpr uint32_t BR_STAGED = uint32_t(offsetof(TooieBkBranch, staged));
constexpr uint32_t BR_COMMITTED = uint32_t(offsetof(TooieBkBranch, committed));
constexpr uint32_t SIG_MODEL = uint32_t(offsetof(TooieBkBranchSig, model));
constexpr uint32_t SIG_COUNT = uint32_t(offsetof(TooieBkBranchSig, count));
constexpr uint32_t SIG_MASK0 = uint32_t(offsetof(TooieBkBranchSig, masks));
void branch_graph(uint32_t control) {
    wr(SELECT_TABLE_PTR, SELECT_TABLE);
    wr(SELECT_TABLE + 2u * 4u, 0x800DCF48u);    // bone
    wr(SELECT_TABLE + 3u * 4u, 0x800DD024u);    // silhouette list
    wr(SELECT_TABLE + 10u * 4u, 0x800DD410u);   // point
    wr(SELECT_TABLE + 12u * 4u, 0x800DD56Cu);   // selector
    wr(SELECT_TABLE + 17u * 4u, 0x800DD65Cu);   // plain list
    wr(SELECT_TABLE + 24u * 4u, 0x800DD998u);   // leaf
    req(rw(MODEL + 4u) == 0x40u, "geometry offset of the synthetic model");
    const uint32_t node = MODEL + 0x40u;
    wr(node, 12u);            // type-12 selector, no sibling
    wr(node + 4u, 0u);
    wh(node + 8u, 2u);        // two children
    wh(node + 10u, 1u);       // control index 1
    wr(node + 12u, 0x20u);    // child offsets
    wr(node + 16u, 0x30u);
    wr(node + 0x20u, 24u);    // first type-24 leaf, no sibling
    wr(node + 0x24u, 0u);
    wr(node + 0x30u, 24u);    // second type-24 leaf, no sibling
    wr(node + 0x34u, 0u);
    wr(SELECT_CONTROL1, control);   // positive: that one-based child
}
uint32_t branch_entry(uint32_t id) {
    for (uint32_t i = 0; i < TOOIE_BK_BRANCH_ENTRIES; ++i) {
        const uint32_t e = BKW(shadow_branches) + i * uint32_t(sizeof(TooieBkBranch));
        if (rw(e + BR_ID) == id) {
            return e;
        }
    }
    throw Fail("no shadow branch entry for body " + hex(id));
}
void branch_sig(uint32_t sig, uint32_t mask, const std::string& why) {
    req(rw(sig + SIG_MODEL) == MODEL, why + ": signature model");
    req(rw(sig + SIG_COUNT) == 1u, why + ": one executed selector");
    req(rw(sig + SIG_MASK0) == mask, why + ": selector mask " + hex(rw(sig + SIG_MASK0)) + " != " + hex(mask));
}
void c16_branch() {
    fresh();
    s.view = 1u;
    s.phase = 5u;
    wh(MODEL + 10u, 0x40u);
    wr(RCV, DESCR + 7u * 0x30u);
    wr(BRW(births) + 28u, 5u);
    wb(ALIVE, 0x01u);
    wh(RCV + 0x76u, 3u << 7);
    const uint32_t projection = sid(3u, 0u, 2u, 1u, 5u);
    // Frames: baseline (first sight), unchanged, changed visible alternative, unchanged after submission.
    const uint32_t controls[4] = {1u, 1u, 2u, 2u};
    const uint32_t masks[4] = {0x1u, 0x1u, 0x2u, 0x2u};
    const uint32_t flags[4] = {0x00000002u, 0x0201154Au, 0x00000002u, 0x0201154Au};
    const uint32_t cut_delta[4] = {0u, 0u, 1u, 0u};
    const char* const why[4] = {
        "first sight snaps: kept ID with IGNORE",
        "unchanged committed signature recovers the shadow policy",
        "changed visible alternative: one kept-ID skip",
        "after submission the new signature recovers"};
    uint32_t body = 0;
    for (uint32_t f = 0; f < 4u; ++f) {
        if (f) {
            next_frame();
        }
        camera();
        branch_graph(controls[f]);
        req(rw(C838) == 0u && rw(CEC4) == 0u, "appearance mode 0 with installed leaf 0");
        gcall(candidate::tooie_bk_shadow_route, 0u, 0u);
        gcall(candidate::tooie_bk_shadow_begin, RCV, FRAME_A, 0u);
        const uint32_t token = gcall(candidate::tooie_bk_de448_begin, POS, MODEL);
        req(rw(SHW(projection)) == projection && rw(SHW(projection_open)) == 1u && rw(BKW(draw_depth)) == 1u,
            "actual shadow scope owns this draw");
        if (f == 0u) {
            body = rw(OWN(id));
        }
        req(body != 0u && rw(OWN(id)) == body && rw(BKW(shadow_body_id)) == body &&
                rw(BKW(cur_drawn_model_transform_id)) == body,
            "the shadow body keeps its owner ID as the current draw ID");
        const uint32_t declined = rw(BKW(shadow_declined));
        const uint32_t cuts = rw(BKW(shadow_cuts));
        draw(MODEL);
        words(G0 + 80u, {0x6400000Cu, projection, flags[f], 0u, 0xDA380005u}, why[f]);
        req(rw(BKW(shadow_declined)) == declined, "supported preflight: shadow_declined unchanged");
        if (f != 0u) {
            req(rw(BKW(shadow_cuts)) == cuts + cut_delta[f], std::string(why[f]) + ": actual shadow cut counter");
        }
        const uint32_t entry = branch_entry(body);
        req(rw(entry + BR_STAGED_VALID) != 0u, "actual DE498 staged a supported signature");
        branch_sig(entry + BR_STAGED, masks[f], "staged");
        gcall(candidate::tooie_bk_de448_end, token, BUF);
        gcall(candidate::tooie_bk_shadow_end, FRAME_A);
        req(rw(OWN(kind)) == TOOIE_BK_OWNER_NONE && !rw(SHW(projection_open)) && !rw(BKW(draw_depth)) && !rw(BKW(root_depth)),
            "scope and draw closed by actual helpers");
        const uint32_t commits = rw(BKW(branch_commits));
        gcall(candidate::tooie_bk_branch_submitted);
        req(rw(BKW(branch_commits)) > commits && rw(entry + BR_COMMITTED_VALID) != 0u,
            "actual submission commits the staged signature");
        branch_sig(entry + BR_COMMITTED, masks[f], "committed");
    }
}
// Six-word o32 ABI and its test-only negative channel.
void abi_negative() {
    fresh();
    req(draw(MODEL, -0.5f) == MODEL, "a3 scale and stack extra/model words");
    req(one("19750")[2] == fb(-0.5f) && one("DE2A4")[G_SCALE] == fb(-0.5f) && one("19750")[3] == EXTRA,
        "a3 scale and stack extra/model words");

    fresh();
    draw(MODEL, -0.5f, POS, ROT, EXTRA, true);
    bool caught = false;
    try {
        req(one("19750")[2] == fb(-0.5f) && one("DE2A4")[G_SCALE] == fb(-0.5f), "scale argument");
    } catch (const Fail&) {
        caught = true;
    }
    req(caught, "test-only wrong-channel scale (f12, a3=0) fails the real argument assertion");
}

// Current projected-model boundary cases. The original R5 STRETCH carry was retired by the
// BK camera conversion: model_patches.c chooses AUTO shadow/WORLD/IGNORE words directly,
// the camera producer publishes CAM_POLICY_WORLD, and E4640 restores that saved production. Keep the
// first-sight/continuity ID checks, independent shadow owner, redirect and fixed restore checks.
#define TOK(f) (kCs + uint32_t(offsetof(TooieCameraState, token) + offsetof(TooieCameraToken, f)))

// 17. Current AUTO projection policies, kept owner IDs and saved-camera restoration.
void r5_shadow_seed() {
    fresh();
    s.view = 1u;
    s.phase = 5u;
    wh(MODEL + 10u, 0x40u);
    wr(RCV, DESCR + 7u * 0x30u);
    wr(BRW(births) + 28u, 5u);
    wb(ALIVE, 0x01u);
    wh(RCV + 0x76u, 3u << 7);
}
// One shadow frame with the actual scope; `redirect` seeds the c11 fill plus a PAID token for it before the draw.
void r5_shadow_frame(uint32_t f, uint32_t saved_policy, bool unrelated_palette_view, bool redirect) {
    if (f) {
        gcall(candidate::tooie_bk_branch_submitted);
        next_frame();
    }
    camera();
    saved_world();
    wr(SAV(policy), saved_policy);
    // Coherent view 1: the shadow getter (s.view), the saved production, the camera record's per-view ID and D_80127674.
    wr(SAV(view), 1u);
    wr(kCs + uint32_t(offsetof(TooieCameraState, camera)) + 16u + 4u * 1u, CAM_ID);
    wr(0x80127674u, 1u);
    if (redirect) {
        wr(D508, 1u);
        wr(FIL(0, base), GPOOL);
        wr(FIL(0, end), GPOOL + 0x10000u);
        wr(FIL(0, valid), 1u);
        wr(FIL(0, epoch), 1u);
        wr(FIL(0, extra), 8u);
        wr(TOK(paid), 1u);
        wr(TOK(epoch), 1u);
        wr(TOK(slot_base), GPOOL);
    }
    gcall(candidate::tooie_bk_shadow_route, 0u, 0u);
    gcall(candidate::tooie_bk_shadow_begin, RCV, FRAME_A, 0u);
    const uint32_t token = gcall(candidate::tooie_bk_de448_begin, POS, MODEL);
    // Written immediately before the draw so no shadow setup can replace it: a palette context of another view would refuse
    // the actor join; the shadow's own join must not use it.
    if (unrelated_palette_view) wr(ACW(view), 3u);
    draw(MODEL);
    gcall(candidate::tooie_bk_de448_end, token, BUF);
    gcall(candidate::tooie_bk_shadow_end, FRAME_A);
}
void c17_r5_aspect() {
    const uint32_t projection = sid(3u, 0u, 2u, 1u, 5u);
    // a. Current WORLD, unrelated palette view: shadow ownership is independent of the actor
    //    palette join. First sight keeps its ID with IGNORE; continuity uses the AUTO shadow word.
    r5_shadow_seed();
    r5_shadow_frame(0u, 0x02008AAAu, true, false);
    words(G0 + 80u, {0x6400000Cu, projection, 0x00000002u, 0u, 0xDA380005u}, "shadow first sight: kept ID, IGNORE");
    r5_shadow_frame(1u, 0x02008AAAu, true, false);
    words(G0 + 80u, {0x6400000Cu, projection, 0x0201154Au, 0u, 0xDA380005u}, "shadow continuity: own ID and AUTO policy");

    // b. Default palette context: the same shadow ID/cut policies remain unchanged.
    r5_shadow_seed();
    r5_shadow_frame(0u, 0x02008AAAu, false, false);
    words(G0 + 80u, {0x6400000Cu, projection, 0x00000002u, 0u, 0xDA380005u}, "ordinary WORLD: first sight unchanged");
    r5_shadow_frame(1u, 0x02008AAAu, false, false);
    words(G0 + 80u, {0x6400000Cu, projection, 0x0201154Au, 0u, 0xDA380005u}, "ordinary WORLD: continuity unchanged");

    // c. Redirected list with a PAID fill token: the shadow ID and AUTO word stay the same.
    //    There is no historical MAIN-only STRETCH carry in the current owner.
    r5_shadow_seed();
    r5_shadow_frame(0u, 0x02008AAAu, false, false);
    r5_shadow_frame(1u, 0x02008AAAu, false, true);
    words(G0 + 80u, {0x6400000Cu, projection, 0x0201154Au, 0u}, "redirected shadow: kept ID and AUTO policy");

    // d. Actor palette with the current WORLD saved production (view 0): actor admission
    //    requires that exact policy. The projection uses WORLD; actual E4640 restores its
    //    ID/policy and the fixed matrix fallback (this fixture seeds no float block).
    fresh();
    palette_seed();
    wr(SAV(policy), 0x02008AAAu);
    draw(PA_MODEL);
    {
        const uint32_t at = G0 + 80u;
        const uint32_t pid = rw(at + 28u);
        req((pid >> 28) == 9u, "palette still admits on the DE498 cursor");
        words(at, {
            0xE0525464u, 0x10000064u,                    // palette Enable
            0x6400000Cu, pid + 1u, 0x02010AA9u, 0u,      // palette modelview group (unchanged)
            0x6400000Cu, pid, 0x02008AAAu, 0u,           // bit40 projection uses WORLD/AUTO
            0xDA380005u, MPOOL + 0x80000000u,
            0xDB060014u, ph(MPOOL + 128u),
            0xDE2A4001u, PA_MODEL + 0x100u,
            0x6400000Cu, CAM_ID, 0x02008AAAu, 0u,        // actual E4640 restores the saved WORLD word
            0xDA380007u, CAM_MATRIX + 0x80000000u,
            FILL},
            "actor WORLD projection and the actual E4640 saved-camera restore");
        gcall(candidate::tooie_actor_palette_end, BUF);
    }

    // e. Menu/UI owner: its independent projection mirror keeps WORLD under the current saved WORLD.
    fresh();
    camera();
    saved_world();
    wr(SAV(policy), 0x02008AAAu);
    wh(MODEL + 10u, 0x40u);
    wr(OWN(kind), TOOIE_BK_OWNER_MENU);
    wr(OWN(id), 0x30000200u);
    wr(BKW(cur_drawn_model_transform_id), 0x30000200u);
    wr(BKW(cur_drawn_model_skip_interpolation), 0u);
    draw(MODEL);
    words(G0 + 80u, {0x6400000Cu, 0x30080200u, 0x02008AAAu, 0u, 0xDA380005u}, "menu mirror keeps its ID and WORLD policy");
}

struct Case { const char* name; void (*fn)(); };
const Case cases[] = {
    {"01 ordinary operation", c01_basic},
    {"02 rejects and norms", c02_rejects},
    {"03 sections/colors/depth", c03_sections_colors},
    {"04 fade", c04_fade},
    {"05 animated slots and setup", c05_animated_setup},
    {"06 look-at", c06_lookat},
    {"07 animation/zone/deform", c07_animation},
    {"08 extra transform", c08_extra},
    {"09 bit40", c09_bit40},
    {"10 menu/UI owners", c10_owner},
    {"10 actor palette", c10_palette},
    {"11 camera refusals", c11_camera},
    {"12 float rerun", c12_float},
    {"13 callbacks", c13_callbacks},
    {"14 nesting and overflow", c14_nested},
    {"15 graph flag flips", c15_flags},
    {"16 shadow frames", c16_shadow_frames},
    {"16 supported visible branch", c16_branch},
    {"17 current projected aspect", c17_r5_aspect},
    {"ABI six-word and negative", abi_negative},
};
} // namespace mf
