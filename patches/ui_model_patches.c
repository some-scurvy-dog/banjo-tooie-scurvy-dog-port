/* func_800DF944, the core UI model draw, with BK-style identity for its direct func_800DE498 draw.
 * Original operation: Banjo-Tooie decompilation 7f7beddac98802b2a9002eeb2fdaf06b0f219890
 * src/core2/1EB5E70.c func_800DF944 (qualified: same body bytes, relocations and bindings).
 * Identity expression adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b
 * patches/projection_transform_tagging.c func_803163A8 (lexical save/set/draw/restore of a per-element
 * model ID) and patches/hud_transform_tagging.c (per-drawer/item IDs); keep this attribution and the
 * upstream licence notice with this file.
 * DF944 exposes no element field at its DE498 call, so the element is the drawn model (DE498's sixth
 * argument) and the index is that model's draw ordinal within one construction. This file is the sole
 * owner of that identity; it replaces the native bk_ui owner and tools/baseline/ui_scope.hpp. */
#define TOOIE_CAMERA_GUEST 1
#define TOOIE_BRIDGE_GUEST 1
#include "camera_identity.h"
#include "bk_pipeline.h"
#include "menu_patches.h"
#include "core2/1EB5E70.h"
#include "camera_aspect.h"

#if !defined(TOOIE_BK_PIPELINE) || !TOOIE_BK_PIPELINE
#error "ui_model_patches.c requires the BK pipeline selection (tooie_camera_main_admitted)"
#endif

#pragma STDC FP_CONTRACT OFF

#ifndef RECOMP_FORCE_PATCH
#define RECOMP_FORCE_PATCH __attribute__((section(".recomp_force_patch"), noinline))
#endif

#define TOOIE_UI_STATE_SECTION __attribute__((section(".tooie_ui_state")))
#define TOOIE_UI_HELPER __attribute__((section(".tooie_ui_helpers"), noinline))

/* Admission limits, NOT claimed original-game maxima. One stride is one model/sprite component pair;
 * only the model component is used here. */
#define TOOIE_UI_MODELS 8u
#define TOOIE_UI_ORDINALS 8u
#define TOOIE_UI_STRIDE 512u
#define TOOIE_UI_FIRST_ID 0x30100000u
#define TOOIE_UI_END_ID (TOOIE_UI_FIRST_ID + TOOIE_UI_MODELS * TOOIE_UI_ORDINALS * TOOIE_UI_STRIDE)

/* Raw BK diagnostics.frames value that means there is no construction frame. */
#define TOOIE_UI_RAW_FRAME_INVALID 0xFFFFFFFFu

/* Original callees and globals as A7 declares them; none is defined here. */
extern void func_800E42F0(u32, s32);
extern void func_800EFA4C(f32 *, f32, f32, f32);
extern void func_800EFD24(f32 *);
extern void *func_800A89F8(void);
extern f32 func_800A8AF0(void *);
extern int func_800DF830(s32);
extern int func_800DF440(s32);
extern int func_800DE498(void *render_buffers, f32 *position, f32 *rotation, f32 scale, f32 *transform,
                         u8 *model_bin);
extern void func_800E4640(u32);
extern s16 widescreen_enabled;

/* Existing menu owner scope (bk_pipeline.c): pushes the MENU owner and saves the enclosing skip/owner. */
u32 tooie_bk_menu_model_begin(u32 id, u32 cut);
void tooie_bk_menu_model_end(u32 token);

typedef struct TooieUiEntry {
    u32 model;
    u32 frame;
    u32 count;
    u32 drawn[TOOIE_UI_ORDINALS];
} TooieUiEntry;

/* last_frame: the last observed raw BK frame. active: an admitted draw is open between its begin and
 * end; it belongs to that lexical activation, not to the construction history. */
typedef struct TooieUiState {
    u32 last_frame;
    u32 active;
    TooieUiEntry entries[TOOIE_UI_MODELS];
} TooieUiState;

/* id 0 means refused, so the draw stays original. */
typedef struct TooieUiDecision {
    u32 id;
    u32 cut;
} TooieUiDecision;

_Static_assert(sizeof(u32) == 4u, "u32 must be 32 bits wide");
_Static_assert(TOOIE_UI_END_ID == 0x30108000u, "UI model domain end");
_Static_assert(TOOIE_UI_FIRST_ID == TOOIE_BK_UI_ID_START && TOOIE_UI_END_ID == TOOIE_BK_UI_ID_END,
               "UI identities are the bk_pipeline.h UI domain");
_Static_assert(TOOIE_UI_STRIDE == 2u * TOOIE_BK_TRANSFORM_ID_COUNT,
               "UI identities are the UI domain's model components");
_Static_assert(sizeof(TooieUiEntry) == 44u && __builtin_offsetof(TooieUiEntry, frame) == 4u &&
               __builtin_offsetof(TooieUiEntry, count) == 8u && __builtin_offsetof(TooieUiEntry, drawn) == 12u,
               "UI entry layout");
_Static_assert(sizeof(TooieUiState) == 360u && __builtin_offsetof(TooieUiState, active) == 4u &&
               __builtin_offsetof(TooieUiState, entries) == 8u, "UI state layout");

/* Zero image in .tooie_ui_state: loaded with the patch data, never left to unallocated BSS. */
static TooieUiState ui_state TOOIE_UI_STATE_SECTION = { 0 };

TOOIE_UI_HELPER static void ui_reset_history(void)
{
    TooieUiEntry *entry;
    u32 slot;
    u32 ordinal;

    for (slot = 0u; slot < TOOIE_UI_MODELS; slot++) {
        entry = &ui_state.entries[slot];
        entry->model = 0u;
        entry->frame = 0u;
        entry->count = 0u;
        for (ordinal = 0u; ordinal < TOOIE_UI_ORDINALS; ordinal++) {
            entry->drawn[ordinal] = 0u;
        }
    }
}

/* Observe the raw BK frame. A decrease restarts the history. Returns the construction frame, raw + 1;
 * the invalid raw value gives 0 (no construction). */
TOOIE_UI_HELPER static u32 ui_observe_frame(void)
{
    u32 raw = tooie_bk_state.diagnostics.frames;

    if (raw < ui_state.last_frame) {
        ui_reset_history();
    }
    ui_state.last_frame = raw;
    if (raw == TOOIE_UI_RAW_FRAME_INVALID) {
        return 0u;
    }
    return raw + 1u;
}

/* One eligible DF944 draw of model in construction frame. Refused: no model or frame, every slot held by
 * a model drawn in this or the previous construction, or more than TOOIE_UI_ORDINALS draws of this
 * model in this construction. A model keeps its slot while it draws. */
TOOIE_UI_HELPER static TooieUiDecision ui_draw(u32 model, u32 frame)
{
    TooieUiDecision refused = { 0u, 0u };
    TooieUiDecision decision;
    TooieUiEntry *entry;
    u32 slot;
    u32 candidate;
    u32 ordinal;
    u32 last_frame;
    u32 previous;

    if (model == 0u || frame == 0u) {
        return refused;
    }

    /* The slot this model already holds. */
    slot = TOOIE_UI_MODELS;
    for (candidate = 0u; candidate < TOOIE_UI_MODELS; candidate++) {
        if (ui_state.entries[candidate].model == model) {
            slot = candidate;
            break;
        }
    }

    if (slot == TOOIE_UI_MODELS) {
        /* A free slot first, else one whose model drew in neither this nor the previous construction. */
        for (candidate = 0u; candidate < TOOIE_UI_MODELS; candidate++) {
            if (ui_state.entries[candidate].model == 0u) {
                slot = candidate;
                break;
            }
        }
        if (slot == TOOIE_UI_MODELS) {
            for (candidate = 0u; candidate < TOOIE_UI_MODELS; candidate++) {
                last_frame = ui_state.entries[candidate].frame;
                if (frame > last_frame && frame - last_frame > 1u) {
                    slot = candidate;
                    break;
                }
            }
        }
        if (slot == TOOIE_UI_MODELS) {
            return refused;
        }
        entry = &ui_state.entries[slot];
        entry->model = model;
        entry->frame = frame;
        entry->count = 0u;
        for (ordinal = 0u; ordinal < TOOIE_UI_ORDINALS; ordinal++) {
            entry->drawn[ordinal] = 0u;
        }
    }

    entry = &ui_state.entries[slot];
    if (entry->frame != frame) {
        entry->frame = frame;
        entry->count = 0u;
    }
    if (entry->count >= TOOIE_UI_ORDINALS) {
        return refused;
    }
    ordinal = entry->count;
    entry->count = ordinal + 1u;

    /* History continues only from the previous construction at the same ordinal. */
    previous = entry->drawn[ordinal];
    decision.cut = previous == 0u || frame <= previous || frame - previous != 1u;
    entry->drawn[ordinal] = frame;
    decision.id = TOOIE_UI_FIRST_ID + (slot * TOOIE_UI_ORDINALS + ordinal) * TOOIE_UI_STRIDE;
    return decision;
}

/* Before DF944's direct DE498: the owned token for this draw, or 0 to leave it untagged. Only a
 * top-level draw with no BK owner, outside the gated menu model, in the camera MAIN construction is
 * eligible; eligibility refusals consume no ordinal. */
TOOIE_UI_HELPER static u32 ui_model_begin(u32 model)
{
    TooieUiDecision decision;
    u32 frame;
    u32 token;

    frame = ui_observe_frame();
    if (frame == 0u) {
        return 0u;
    }
    if (ui_state.active != 0u) {
        return 0u;
    }
    if (tooie_bk_state.owner.kind != TOOIE_BK_OWNER_NONE) {
        return 0u;
    }
    if (tooie_bk_state.draw_depth != 0u) {
        return 0u;
    }
    if (tooie_bk_state.root_depth != 0u) {
        return 0u;
    }
    /* The authenticated fxdialog3 model belongs to the option-box owner, even when that owner refused it. */
    if (tooie_menu_model_gated()) {
        return 0u;
    }
    if (!tooie_camera_main_admitted()) {
        return 0u;
    }

    /* Eligible: the ordinal is recorded even when the token is refused below. */
    decision = ui_draw(model, frame);
    if (decision.id == 0u) {
        return 0u;
    }
    /* Direct DE498 call: no own-DE448 cut bit. */
    token = tooie_bk_menu_model_begin(decision.id, decision.cut);
    if (token != 0u) {
        ui_state.active = 1u;
    }
    return token;
}

/* After DF944's direct DE498: close exactly the token this activation opened. */
TOOIE_UI_HELPER static void ui_model_end(u32 token)
{
    tooie_bk_menu_model_end(token);
    ui_state.active = 0u;
}

/* Original DF944. The only addition is the identity scope around its direct DE498 call; a refused or
 * absent identity leaves that call, its arguments and the cleanup unchanged. mode is forwarded to E42F0
 * and enables the original widescreen x correction. */
RECOMP_FORCE_PATCH ImageStruct *func_800DF944(u32 buffers, f32 *coords, f32 roll, f32 size, f32 *offset,
                                              s32 mode, ImageStruct *model)
{
    f32 position[3];
    f32 rotation[3];
    f32 transform[3];
    f32 position_x;
    f32 position_y;
    void *viewport;
    f32 aspect;
    f32 scale;
    u32 token;
    int drawn;

    func_800E42F0(buffers, mode);
    if (coords != 0) {
        position_x = coords[0] * 4.0f - 608.0f;
        position_y = 456.0f - coords[1] * 4.0f;
        func_800EFA4C(position, position_x, position_y, -10.0f);
    } else {
        func_800EFA4C(position, 0.0f, 0.0f, -10.0f);
    }
    if (mode != 0) {
        if (widescreen_enabled != 0) {
            viewport = func_800A89F8();
            aspect = func_800A8AF0(viewport);
            aspect = aspect / 1.3333334f;
            /* @recomp In the anamorphic class the wide loader's screens (gcnewpause, chattract, chintrochar) also draw
             * wide=0 text and sprites, which no television stretch spreads any more: they keep the original 608
             * placement (E42F0, print buffer, kern text). The wide models take the same placement so each screen stays
             * one layout: with the ortho bounds 810/D, the spread 810/(608*D) gives p/608 exactly as a wide=0 element
             * at p, on full-width (AUTO) and narrower (unstretched) views alike. Model size and local geometry keep
             * the original wide geometry (810/D cancels its squeeze). */
            if (tooie_camera_wide_anamorphic()) {
                aspect = tooie_aspect_wide_band_spread(D_80041710);
            }
            position[0] = aspect * position[0];
        }
    }
    func_800EFA4C(rotation, 0.0f, 0.0f, roll);
    if (offset != 0) {
        func_800EFA4C(transform, offset[0], offset[1], 0.0f);
    } else {
        func_800EFD24(transform);
    }
    func_800DF830(0);
    func_800DF440(0);
    scale = 4.0f * size;

    token = ui_model_begin((u32)model);
    drawn = func_800DE498((void *)buffers, position, rotation, scale, transform, (u8 *)model);
    if (token != 0u) {
        ui_model_end(token);
    }

    model = (ImageStruct *)drawn;
    func_800E4640(buffers);
    return model;
}
