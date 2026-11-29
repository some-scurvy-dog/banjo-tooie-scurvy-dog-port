#ifndef TOOIE_BK_PIPELINE_H
#define TOOIE_BK_PIPELINE_H
/* BK-recomp model tagging adapted for Banjo-Tooie (B1 state, B2 owner/root/bone groups).
 * Adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b:
 *   patches/transform_tagging.c         set_model_matrix_group, pop_model_matrix_group,
 *                                       modelRender_draw root group policy
 *   patches/marker_transform_tagging.c  __marker_draw, player_draw owner IDs
 *   patches/transform_ids.h             owner ID ranges
 *   patches/patches.h                   matrix-group convenience macros
 * Keep this attribution and the upstream licence notice with every adapted file. */
#ifdef TOOIE_BRIDGE_GUEST
#include "common.h"
typedef u32 TooieBkWord;
#else
#include <stdint.h>
typedef uint32_t TooieBkWord;
#endif

#define TOOIE_BK_MAGIC 0x424B5031u            /* 'BKP1' */
#define TOOIE_BK_LAYOUT 1u
#define TOOIE_BK_STATE_BYTES (sizeof(struct TooieBkState))

/* Owner IDs (BK transform_ids.h layout, Tooie domains). BK: BANJO_TRANSFORM_ID_START and
 * MARKER_TRANSFORM_ID_START + spawn_index * 256. Tooie keeps 256 IDs per draw sample and has
 * 4 views x 7 phases of samples per owner. Existing live domains stay untouched:
 * product family 0x10000000-0x1FFFFFFF, product labels 0x40000000-0x407FFFFF, bridge
 * 0x90000000+, camera 0xA0000000-0xAFFFFFFF, CPU625 0xB1000000+, backpack621 0xC0000000+. */
#define TOOIE_BK_TRANSFORM_ID_COUNT 256u
#define TOOIE_BK_VIEW_COUNT 4u
#define TOOIE_BK_PHASE_COUNT 7u
#define TOOIE_BK_SAMPLE_COUNT (TOOIE_BK_VIEW_COUNT * TOOIE_BK_PHASE_COUNT)
#define TOOIE_BK_OWNER_STRIDE (TOOIE_BK_SAMPLE_COUNT * TOOIE_BK_TRANSFORM_ID_COUNT)
#define TOOIE_BK_PLAYER_ATTACHMENTS 16u       /* 0 own, 1..7 nested; 8 secondary, 9..15 nested */
#define TOOIE_BK_PLAYER_SECONDARY 8u
#define TOOIE_BK_ACTOR_ATTACHMENTS 4u         /* 0 own, 1..3 nested */
#define TOOIE_BK_ACTOR_OWNER_STRIDE (TOOIE_BK_ACTOR_ATTACHMENTS * TOOIE_BK_OWNER_STRIDE)
#define TOOIE_BK_PLAYER_ID_START 0x20000000u  /* BK BANJO_TRANSFORM_ID_START */
#define TOOIE_BK_PLAYER_ID_END (TOOIE_BK_PLAYER_ID_START + TOOIE_BK_PLAYER_ATTACHMENTS * TOOIE_BK_OWNER_STRIDE)
/* @tooie BK draws one player under BANJO_TRANSFORM_ID_START. Tooie can draw two at once (split Banjo and
 * Kazooie), each its own PlayerState in the D_80135490 roster, so each drawn player keys its whole range
 * (root, nested, secondary and backpack ordinals) by its roster slot, never by the controlled slot. Slot 0
 * keeps the range above; slots 1..7 follow the shadow domain (bk_shadow_attach.inc 0x2001C000-0x20E8C000). */
#define TOOIE_BK_PLAYER_SLOTS 8u
#define TOOIE_BK_PLAYER_SLOT_STRIDE (TOOIE_BK_PLAYER_ATTACHMENTS * TOOIE_BK_OWNER_STRIDE)
#define TOOIE_BK_PLAYER_SLOT_ID_START 0x20E8C000u
#define TOOIE_BK_PLAYER_SLOT_ID_END (TOOIE_BK_PLAYER_SLOT_ID_START + (TOOIE_BK_PLAYER_SLOTS - 1u) * TOOIE_BK_PLAYER_SLOT_STRIDE)
#define TOOIE_BK_ACTOR_ID_START 0x50000000u   /* BK MARKER_TRANSFORM_ID_START */
#define TOOIE_BK_ACTOR_ID_END 0x90000000u
#define TOOIE_BK_ACTOR_GENERATIONS ((TOOIE_BK_ACTOR_ID_END - TOOIE_BK_ACTOR_ID_START) / TOOIE_BK_ACTOR_OWNER_STRIDE)

#define TOOIE_BK_ROOT_DEPTH 8u
#define TOOIE_BK_SCOPE_DEPTH 8u
#define TOOIE_BK_DRAW_DEPTH 8u
#define TOOIE_BK_HANDLER_DEPTH 16u

/* Owner kinds. */
#define TOOIE_BK_OWNER_NONE 0u
#define TOOIE_BK_OWNER_ACTOR 1u
#define TOOIE_BK_OWNER_PLAYER 2u
#define TOOIE_BK_OWNER_SHADOW 3u              /* bk_shadow_attach.inc: shadow producer draws */
#define TOOIE_BK_OWNER_MENU 4u                /* tooie_bk_menu_model_begin: menu models, transition masks, UI models,
                                                 weather particles */
/* menu_scope.hpp model/sprite blocks [START, END); the five transition mask windows follow at END. The DEFB0
 * projection of a menu bit40 model is its model ID + OFFSET (shadow_projection.c), past the transition IDs. */
#define TOOIE_BK_MENU_ID_START 0x30000000u
#define TOOIE_BK_MENU_ID_END 0x30060000u
#define TOOIE_BK_MENU_PROJECTION_OFFSET 0x00080000u
/* @tooie Unowned core DF944 UI models (ui_scope.hpp): 8 models x 8 draw ordinals of model/sprite pairs, 512
 * apart, owned through the same menu owner scope and projected at ID + MENU_PROJECTION_OFFSET, past the menu
 * projection mirror. */
#define TOOIE_BK_UI_ID_START 0x30100000u
#define TOOIE_BK_UI_ID_END 0x30108000u
/* @tooie Weather particles (patches/weather_identity.h, BK WEATHER/RAIN_PARTICLE_TRANSFORM_ID_START): rain drops then
 * leaves, one 256-ID window per spawn serial and draw sample, owned through the same guest model scope. No
 * projection mirror. */
/* @tooie Print and HUD letters (bk_text.inc quads): dialog boxes outside an option occurrence own one 256-ID block
 * each (menu_patches.c), HUD items one 128-glyph page per counter slot (hud_patches.c); HUD items' own MODELVIEW
 * groups follow the weather domain. All after the option-box text and its projection ID 0x30230000. */
#define TOOIE_BK_DIALOG_TEXT_ID_START 0x30240000u
#define TOOIE_BK_DIALOG_TEXT_ID_END (TOOIE_BK_DIALOG_TEXT_ID_START + 16u * 256u)
#define TOOIE_BK_HUD_TEXT_ID_START 0x30250000u
#define TOOIE_BK_HUD_TEXT_ID_END (TOOIE_BK_HUD_TEXT_ID_START + 48u * 128u)
/* Kern text pages of named owners outside HUD items (hud_patches.c): page 0 the pause page header (BK
 * gcpausemenu_printTotalsHeader), pages 1..8 the intro character name lines (BK gcparade_print), 128 glyphs each. */
#define TOOIE_BK_KERN_TEXT_ID_START 0x30252000u
#define TOOIE_BK_KERN_TEXT_ID_END (TOOIE_BK_KERN_TEXT_ID_START + 9u * 128u)
#define TOOIE_BK_DIALOG_PART_ID_START 0x30260000u   /* dialog box frame and portraits, 3 windows per box */
#define TOOIE_BK_DIALOG_PART_ID_END (TOOIE_BK_DIALOG_PART_ID_START + 16u * 3u * 256u)
#define TOOIE_BK_HUD_ID_START 0x3B000000u
#define TOOIE_BK_HUD_ID_END (TOOIE_BK_HUD_ID_START + 48u * 256u)
#define TOOIE_BK_WEATHER_ID_START 0x34000000u
#define TOOIE_BK_WEATHER_ID_END 0x3B000000u
/* @tooie Core emitter particles (patches/particle_identity.h): model particles (BK MODEL_PARTICLE) take one 256-ID
 * window per particle serial and draw sample through the guest model scope; sprite particles (BK NORMAL_PARTICLE)
 * one compact group ID per serial and sample through tooie_bk_particle_group_begin. No projection mirror. */
#define TOOIE_BK_PARTICLE_ID_START 0x01000000u
#define TOOIE_BK_PARTICLE_ID_END 0x0F000000u
#define TOOIE_BK_PARTICLE_SPRITE_ID_START 0x0F000000u
#define TOOIE_BK_PARTICLE_SPRITE_ID_END 0x0F0E0000u
/* Packed prop slots, map base and section roots, the 2.5D actor sprites, and map graph
 * pages. Each root sample has a 256-ID window. Each graph page covers 256 aligned
 * nodes per view independently of traversal order. */
#define TOOIE_BK_PROP_MODEL_START  0xE0000000u
#define TOOIE_BK_PROP_MODEL_END    0xEE000000u
#define TOOIE_BK_PROP_SPRITE_START 0xEE000000u
#define TOOIE_BK_PROP_SPRITE_END   0xEE0E0000u
#define TOOIE_BK_MAP_START         0xEE100000u
#define TOOIE_BK_MAP_END           0xEE180000u
#define TOOIE_BK_ACTOR_SPRITE_START 0xEE200000u
#define TOOIE_BK_MAP_NODE_START    0xEE400000u
#define TOOIE_BK_MAP_NODE_END      0xEF000000u


struct TooieBkOwner {
    /* birth: an actor's creation generation; a player's drawing roster slot + 1 (0: no player identity). */
    TooieBkWord kind, birth, view, phase, base_attachment, attachments, own_draw_pending, id;
};
struct TooieBkRootFrame {
    TooieBkWord pushed_group, outer_offset, outer_uses_bones, outer_skip_all;
};
struct TooieBkScope {
    TooieBkWord prev_transform_id, nested;
    struct TooieBkOwner prev;
};
struct TooieBkDiagnostics {
    TooieBkWord frames, roots, root_groups, groups, late_closes, offset_overflow;
    TooieBkWord scope_overflow, root_overflow, parsed_arms, parsed_waits, suppressed_waits, player_untagged;
};
/* @tooie Visible-branch continuity (bk_select.inc): per PLAYER body sample, the executed selector choices
 * staged by its body draws in the current construction and committed at the last submission. */
#define TOOIE_BK_BRANCH_ENTRIES 8u
#define TOOIE_BK_BRANCH_SELECTORS 16u         /* executed selector occurrences per body (handler slots: 16) */
#define TOOIE_BK_BRANCH_LATCHES 4u            /* player owner samples decided in one construction */
#define TOOIE_BK_SELECT_CONTROLS 60u          /* D_8012C850..D_8012C93F */
struct TooieBkBranchSig {
    TooieBkWord model, count, masks[TOOIE_BK_BRANCH_SELECTORS];   /* executed child mask per selector, walk order */
};
struct TooieBkBranch {
    TooieBkWord id, staged_frame, staged_valid, committed_valid;
    struct TooieBkBranchSig staged, committed;
};
struct TooieBkBranchLatch { TooieBkWord owner, snap; };
/* Private guest state. graphics_patches.c owns the parsed queue and submission fence;
 * guest model helpers own the remaining fields. Native reports receive a separate shared snapshot. */
struct TooieBkState {
    TooieBkWord magic, layout;
    /* B1: one-message OSMesgQueue (24 bytes), its message slot and the single outstanding arm. */
    TooieBkWord parsed_queue[6], parsed_message, parsed_armed, parsed_root, draw_depth;
    /* B2: BK transform_tagging.c globals. */
    TooieBkWord skip_all_interpolation, cur_drawn_model_transform_id, cur_drawn_model_skip_interpolation;
    TooieBkWord cur_model_transform_id_offset, cur_model_uses_bones, root_depth, scope_depth, body_route;
    struct TooieBkOwner owner;
    struct TooieBkRootFrame roots[TOOIE_BK_ROOT_DEPTH];
    struct TooieBkScope scopes[TOOIE_BK_SCOPE_DEPTH];
    TooieBkWord draw_roots[TOOIE_BK_DRAW_DEPTH];   /* root_depth at each DE448 entry */
    /* Packet2 original-handler hooks (billboards): opened group per invocation, keyed by the
     * invocation's lexical activation key, the address of the owner's handler_key local
     * (patches/model_geometry.c). It is kept in the word named sp because the former native seam keyed
     * it by the handler's own SP. A path that skipped the begin seam never pops another's group. */
    TooieBkWord handler_depth, attachment_token;
    struct { TooieBkWord sp, opened; } handlers[TOOIE_BK_HANDLER_DEPTH];
    struct TooieBkDiagnostics diagnostics;
    /* Type-12 selector numbering (bk_select.inc): bit d is set while root frame d is a reserved PLAYER or
     * owned projected-shadow root; select_declined counts such roots kept on the original numbering.
     * Selector frames live in handlers[] (sp = the selector activation's key, the address of
     * func_800DD56C's selector_key local, formerly the activation's native SP; opened = its base ordinal). */
    TooieBkWord select_roots, select_declined;
    /* @tooie Visible-branch continuity. branch_commits and branches[].committed* are written at the A78E8
     * submission seam only (tooie_bk_branch_submitted, with tooie_bk_branch_commit); guest helpers own all of it. */
    TooieBkWord branch_cuts, branch_declined, branch_latch_overflow, branch_commits;
    struct TooieBkBranchLatch branch_latches[TOOIE_BK_BRANCH_LATCHES];
    struct TooieBkBranch branches[TOOIE_BK_BRANCH_ENTRIES];
    /* @tooie Projected-shadow branch continuity (bk_shadow_attach.inc tooie_bk_shadow_project, DEFB0): its own
     * table keyed by shadow body sample IDs, never the player's, committed at A78E8 with branches[].
     * shadow_body_id: the current A6250 activation's tagged body sample; shadow_body_snap: its DEFB0
     * decision, followed by that activation's attachment. shadow_projected: the open shadow scope is an
     * A6250 body or attachment (not the blob), whose root takes the type-12 reservation above. */
    TooieBkWord shadow_cuts, shadow_declined, shadow_body_id, shadow_body_snap, shadow_projected;
    struct TooieBkBranch shadow_branches[TOOIE_BK_BRANCH_ENTRIES];
};
/* Shadow producer route and discontinuity state (bk_shadow_attach.inc), layout2. The camera
 * DEFB0/compositor helpers (shadow_projection.c, BK branch) read projection*, body_frame. */
#define TOOIE_BK_SHADOW_MAGIC 0x424B5331u     /* 'BKS1' */
#define TOOIE_BK_SHADOW_LAYOUT 2u
#define TOOIE_BK_SHADOW_SLOTS 8u              /* D_80135490 owner slots */
#define TOOIE_BK_SHADOW_LIGHT_SLOTS 64u       /* light route slots for actual handles (any positive value) */
#define TOOIE_BK_SHADOW_BYTES (sizeof(struct TooieBkShadow))
struct TooieBkLightSlot {
    TooieBkWord handle;              /* actual one-based light handle held by this route slot; 0 free */
    TooieBkWord birth;               /* that handle's allocation serial (C8B78 return); 0 not seen */
    TooieBkWord drawn_frame;         /* BK float frame of this slot's last draw */
    TooieBkWord skip_until;          /* last BK float frame whose samples of this slot snap */
};
struct TooieBkShadow {
    TooieBkWord magic, layout;
    TooieBkWord route;               /* pending projected route from A6CF0/A6D60: 1 fallback, 2 light; 0 none */
    TooieBkWord light;               /* pending local-light handle (A6B24 s0) */
    TooieBkWord serial;              /* light allocation serial: C8A98 returns */
    TooieBkWord resets;              /* light vector init/free/loader resets: C90AC/C90D0/C90F4 */
    TooieBkWord body_frame;          /* A6250 frame whose body draw was tagged: full-frame composite */
    TooieBkWord projection;          /* open scope's projection-group ID; 0 snaps (IGNORE) */
    TooieBkWord projection_open;     /* a shadow scope is open for its own draw */
    TooieBkWord scopes, untagged, discontinuities, light_events, evictions;
    TooieBkWord birth[TOOIE_BK_SHADOW_SLOTS];        /* last receiver birth per owner slot */
    TooieBkWord birth_frame[TOOIE_BK_SHADOW_SLOTS];  /* BK float frame of that slot's last birth change */
    struct TooieBkLightSlot lights[TOOIE_BK_SHADOW_LIGHT_SLOTS];
};
#ifdef __cplusplus
#define TOOIE_BK_ASSERT static_assert
#else
#define TOOIE_BK_ASSERT _Static_assert
#endif
TOOIE_BK_ASSERT(sizeof(TooieBkWord) == 4, "BK guest word");
/* bk_select.inc stores one selected-root bit per frame in the u32 select_roots word. */
TOOIE_BK_ASSERT(TOOIE_BK_ROOT_DEPTH <= sizeof(TooieBkWord) * 8u, "selected-root bit capacity");
TOOIE_BK_ASSERT(TOOIE_BK_PLAYER_ID_END <= 0x40000000u && TOOIE_BK_PLAYER_SLOT_ID_END <= 0x40000000u &&
    TOOIE_BK_PLAYER_SLOT_STRIDE == 0x1C000u && TOOIE_BK_ACTOR_ID_START >= 0x40800000u &&
    TOOIE_BK_ACTOR_GENERATIONS == 37449u &&
    (unsigned long long)TOOIE_BK_ACTOR_ID_START +
    (unsigned long long)TOOIE_BK_ACTOR_GENERATIONS * TOOIE_BK_ACTOR_OWNER_STRIDE <= TOOIE_BK_ACTOR_ID_END,
    "BK owner domains disjoint from live Tooie domains");
TOOIE_BK_ASSERT(TOOIE_BK_UI_ID_START >= TOOIE_BK_MENU_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET &&
    TOOIE_BK_UI_ID_START + TOOIE_BK_MENU_PROJECTION_OFFSET >= TOOIE_BK_UI_ID_END &&
    TOOIE_BK_UI_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET <= 0x40000000u &&
    !(TOOIE_BK_UI_ID_START % (2u * TOOIE_BK_TRANSFORM_ID_COUNT)),
    "UI models and their projections follow the menu projection mirror, below the product labels");
TOOIE_BK_ASSERT(TOOIE_BK_WEATHER_ID_START >= TOOIE_BK_UI_ID_END + TOOIE_BK_MENU_PROJECTION_OFFSET &&
    TOOIE_BK_WEATHER_ID_START >= 0x30230000u && TOOIE_BK_WEATHER_ID_END <= 0x40000000u &&
    !(TOOIE_BK_WEATHER_ID_START % TOOIE_BK_TRANSFORM_ID_COUNT),
    "weather particles follow the UI projection mirror and the option-box text, below the product labels");
TOOIE_BK_ASSERT(TOOIE_BK_DIALOG_TEXT_ID_START > 0x30230000u && TOOIE_BK_DIALOG_TEXT_ID_END <= TOOIE_BK_HUD_TEXT_ID_START &&
    TOOIE_BK_HUD_TEXT_ID_END <= TOOIE_BK_KERN_TEXT_ID_START && TOOIE_BK_KERN_TEXT_ID_END <= TOOIE_BK_DIALOG_PART_ID_START &&
    TOOIE_BK_DIALOG_PART_ID_END <= TOOIE_BK_WEATHER_ID_START && TOOIE_BK_HUD_ID_START >= TOOIE_BK_WEATHER_ID_END &&
    TOOIE_BK_HUD_ID_END <= 0x40000000u, "dialog and HUD letters and HUD items between the option text and the labels");
TOOIE_BK_ASSERT(TOOIE_BK_PARTICLE_ID_START != 0u && TOOIE_BK_PARTICLE_ID_END <= TOOIE_BK_PARTICLE_SPRITE_ID_START &&
    TOOIE_BK_PARTICLE_SPRITE_ID_END <= 0x10000000u && !(TOOIE_BK_PARTICLE_ID_START % TOOIE_BK_TRANSFORM_ID_COUNT),
    "emitter model and sprite particles lie below the product family domain");
#undef TOOIE_BK_ASSERT
#define TOOIE_BK_PARSED_QUEUE_OFFSET (__builtin_offsetof(struct TooieBkState, parsed_queue))
#define TOOIE_BK_PARSED_MESSAGE_OFFSET (__builtin_offsetof(struct TooieBkState, parsed_message))
#define TOOIE_BK_PARSED_ARMED_OFFSET (__builtin_offsetof(struct TooieBkState, parsed_armed))
#define TOOIE_BK_PARSED_ROOT_OFFSET (__builtin_offsetof(struct TooieBkState, parsed_root))
#define TOOIE_BK_DIAGNOSTICS_OFFSET (__builtin_offsetof(struct TooieBkState, diagnostics))
#define TOOIE_BK_OFFSET_WORD_OFFSET (__builtin_offsetof(struct TooieBkState, cur_model_transform_id_offset))
#define TOOIE_BK_BRANCH_COMMITS_OFFSET (__builtin_offsetof(struct TooieBkState, branch_commits))
#define TOOIE_BK_BRANCH_OFFSET (__builtin_offsetof(struct TooieBkState, branches))
#define TOOIE_BK_SHADOW_BRANCH_OFFSET (__builtin_offsetof(struct TooieBkState, shadow_branches))
/* Optional local test readers use the current C layout, never a historical byte position. */
#define TOOIE_BK_DIAG_PARSED_ARMS (__builtin_offsetof(struct TooieBkDiagnostics, parsed_arms))
#define TOOIE_BK_DIAG_PARSED_WAITS (__builtin_offsetof(struct TooieBkDiagnostics, parsed_waits))
#define TOOIE_BK_DIAG_SUPPRESSED_WAITS (__builtin_offsetof(struct TooieBkDiagnostics, suppressed_waits))

/* ---- Visible-branch continuity: pure rules shared by the guest, the native seam and host tests -------
 * Appearance rows of D_80123030, ordered initializer, leaf, teardown (12 bytes each). */
#define TOOIE_BK_ROW0_INIT 0x8010EF70u
#define TOOIE_BK_ROW0_LEAF 0x8010F070u
#define TOOIE_BK_ROW0_TEARDOWN 0x8010F270u
#define TOOIE_BK_ROW1_INIT 0x8010E2C4u
#define TOOIE_BK_ROW1_LEAF 0x8010E4C4u
#define TOOIE_BK_ROW1_TEARDOWN 0x8010E7F4u
/* Controls final at DF0B0 (APPEARANCE_FINALIZATION, ROW1_ADDENDUM). Mode D_8012C838 == 1 runs the selected
 * row after DF0B0: row 0 exactly (EF70/F070/F270), or row 1 exactly (E2C4/E4C4/E7F4) with argument
 * D_8012CA0C nonzero, the E2C4 route that bypasses E204's indirect light iteration. Any other mode runs
 * no initializer and keeps the installed leaf D_8012CEC4, which must be none, F070 or E4C4. `rows` is
 * the six words of rows 0 and 1. Anything else: 0, the guard declines and the draw stays original. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_branch_appearance(TooieBkWord mode, TooieBkWord row, TooieBkWord argument,
    TooieBkWord leaf, const volatile TooieBkWord* rows) {
    if (mode != 1u) return !leaf || leaf == TOOIE_BK_ROW0_LEAF || leaf == TOOIE_BK_ROW1_LEAF;
    if (row == 0u)
        return rows[0] == TOOIE_BK_ROW0_INIT && rows[1] == TOOIE_BK_ROW0_LEAF && rows[2] == TOOIE_BK_ROW0_TEARDOWN;
    if (row == 1u)
        return argument != 0u && rows[3] == TOOIE_BK_ROW1_INIT && rows[4] == TOOIE_BK_ROW1_LEAF &&
            rows[5] == TOOIE_BK_ROW1_TEARDOWN;
    return 0;
}
/* Original 800DD56C choice: control index 0 selects no child (it exits at DD5A8; its delay slot only
 * reads control 0). Otherwise the index's control word: positive selects that one-based child when
 * within the count, zero none, negative the bitmask of its negation over the count. 0: unsupported
 * (count outside 1..32 or index outside the 60 controls). */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_branch_choice(int index, int value, int count, TooieBkWord* mask) {
    TooieBkWord limit;
    if (count <= 0 || count > 32 || index < 0 || index >= (int)TOOIE_BK_SELECT_CONTROLS) return 0;
    limit = count == 32 ? 0xFFFFFFFFu : (1u << count) - 1u;
    if (!index || !value) *mask = 0u;
    else if (value > 0) *mask = value <= count ? 1u << (value - 1) : 0u;
    else *mask = (0u - (TooieBkWord)value) & limit;
    return 1;
}
/* The player's primary body root: its own sample ID, the top-level root of its draw, before any
 * attachment. Only this root decides; nested roots and attachments follow its decision. */
static inline TooieBkWord tooie_bk_branch_is_body(TooieBkWord kind, TooieBkWord id, TooieBkWord owner,
    TooieBkWord attachments, TooieBkWord index, TooieBkWord draw_depth) {
    return kind == TOOIE_BK_OWNER_PLAYER && id && id == owner && !attachments && !index && draw_depth == 1u;
}
static inline TooieBkWord tooie_bk_branch_latched(const volatile struct TooieBkBranchLatch* latches, TooieBkWord owner) {
    const volatile struct TooieBkBranchLatch* latch;
    TooieBkWord i;
    /* This owner's latch, if it has one. Owner 0 never matches and reads no latch here. */
    if (owner) {
        for (i = 0; i < TOOIE_BK_BRANCH_LATCHES; i++) {
            latch = &latches[i];
            if (latch->owner == owner) {
                return latch->snap;
            }
        }
    }
    /* Not latched and a free latch remains: no snap. */
    for (i = 0; i < TOOIE_BK_BRANCH_LATCHES; i++) {
        latch = &latches[i];
        if (!latch->owner) {
            return 0;
        }
    }
    /* A full table cannot retain this owner: snap its body and followers consistently. */
    return owner != 0;
}
static inline void tooie_bk_branch_latch(volatile struct TooieBkBranchLatch* latches, TooieBkWord owner,
    TooieBkWord snap, volatile TooieBkWord* overflow) {
    volatile struct TooieBkBranchLatch* latch;
    TooieBkWord i;
    /* An existing latch accumulates snaps. Owner 0 matches the first free latch (owner word 0),
     * ORs into it and leaves it free. */
    for (i = 0; i < TOOIE_BK_BRANCH_LATCHES; i++) {
        latch = &latches[i];
        if (latch->owner == owner) {
            latch->snap |= snap;
            return;
        }
    }
    /* Otherwise the first free latch takes the owner. */
    for (i = 0; i < TOOIE_BK_BRANCH_LATCHES; i++) {
        latch = &latches[i];
        if (!latch->owner) {
            latch->owner = owner;
            latch->snap = snap;
            return;
        }
    }
    /* Full table: the decision is not retained; only a lost snap is counted (saturating). */
    if (!snap) {
        return;
    }
    if (*overflow != 0xFFFFFFFFu) {
        *overflow += 1u;
    }
}
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline void tooie_bk_branch_copy(volatile struct TooieBkBranchSig* dst, const volatile struct TooieBkBranchSig* src) {
    TooieBkWord i;
    TooieBkWord mask;
    dst->model = src->model;
    dst->count = src->count;
    /* Masks past src->count are cleared. src->count is read again for every selector. */
    for (i = 0; i < TOOIE_BK_BRANCH_SELECTORS; i++) {
        mask = 0u;
        if (i < src->count) {
            mask = src->masks[i];
        }
        dst->masks[i] = mask;
    }
}
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_branch_equal(const volatile struct TooieBkBranchSig* a, const volatile struct TooieBkBranchSig* b) {
    TooieBkWord i;
    if (a->model != b->model) {
        return 0;
    }
    if (a->count != b->count) {
        return 0;
    }
    /* A count past the mask array is never equal, not even to itself. */
    if (a->count > TOOIE_BK_BRANCH_SELECTORS) {
        return 0;
    }
    for (i = 0; i < a->count; i++) {
        if (a->masks[i] != b->masks[i]) {
            return 0;
        }
    }
    return 1;
}
/* One primary body draw of sample `id` in construction `frame`; `sig` is 0 when the draw is unsupported
 * (unreserved, uncertified appearance or grammar). Stages it: a construction commits only when every
 * body draw of the sample in it was supported and identical. Returns 1 when this draw differs from the
 * committed baseline (the sample's body in the last submitted workload). Unknown baselines conservatively snap until a supported, consistent workload commits. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_branch_body(volatile struct TooieBkBranch* table, TooieBkWord id,
    const volatile struct TooieBkBranchSig* sig, TooieBkWord frame) {
    volatile struct TooieBkBranch* entry = 0;
    volatile struct TooieBkBranch* candidate;
    volatile struct TooieBkBranch* oldest;
    TooieBkWord i;

    /* This sample's entry, if it has one. */
    for (i = 0; i < TOOIE_BK_BRANCH_ENTRIES; i++) {
        candidate = &table[i];
        if (candidate->id == id) {
            entry = candidate;
            break;
        }
    }

    if (!entry) {
        /* Replace the first empty entry, which ends the search even after an older occupied one;
         * else the strictly least recently staged entry, the lowest index winning a tie.
         * Entry 0 starts as `oldest` and is compared with itself first. */
        oldest = &table[0];
        for (i = 0; i < TOOIE_BK_BRANCH_ENTRIES; i++) {
            candidate = &table[i];
            if (!candidate->id) {
                oldest = candidate;
                break;
            }
            if (candidate->staged_frame < oldest->staged_frame) {
                oldest = candidate;
            }
        }
        entry = oldest;
        /* A new entry has nothing staged and no committed baseline. */
        entry->id = id;
        entry->staged_frame = 0;
        entry->staged_valid = 0;
        entry->committed_valid = 0;
    }

    if (entry->staged_frame != frame) {
        /* First body draw of the sample in this construction: stage it, or stage unknown. */
        entry->staged_frame = frame;
        entry->staged_valid = sig != 0;
        if (sig) {
            tooie_bk_branch_copy(&entry->staged, sig);
        }
    }
    else if (entry->staged_valid) {
        /* A later draw in the same construction: unsupported or different makes it unknown. */
        if (!sig || !tooie_bk_branch_equal(&entry->staged, sig)) {
            entry->staged_valid = 0;
        }
    }

    /* Unsupported draws report nothing. Supported draws differ from an unknown baseline, or from a
     * known baseline they do not equal. */
    if (!sig) {
        return 0;
    }
    if (!entry->committed_valid) {
        return 1;
    }
    return !tooie_bk_branch_equal(&entry->committed, sig);
}
/* The owned projected-shadow body at DEFB0 (tooie_bk_shadow_project): stages this draw like a player body
 * (0: unsupported, staged unknown), but returns 1 ONLY for a proven discontinuity: supported choices that
 * differ from a valid committed baseline. First sight, no baseline and unsupported draws prove nothing and
 * keep the shadow's continuous policy, as BK func_802CA7BC skips its shadow only on a detected change. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_shadow_branch(volatile struct TooieBkBranch* table, TooieBkWord id,
    const volatile struct TooieBkBranchSig* sig, TooieBkWord frame) {
    volatile struct TooieBkBranch* entry;
    TooieBkWord i;
    if (!tooie_bk_branch_body(table, id, sig, frame)) {
        return 0;
    }
    /* branch_body differed. Find the entry it used; only a valid baseline proves a discontinuity. */
    for (i = 0; i < TOOIE_BK_BRANCH_ENTRIES; i++) {
        entry = &table[i];
        if (entry->id == id) {
            return entry->committed_valid;
        }
    }
    return 0;
}
/* A78E8, construction `frame` submitted: each sample's committed baseline becomes exactly what this
 * workload drew, or unknown when it drew the sample unsupported, inconsistently, or not at all. A
 * suppressed construction never reaches here, so it never commits. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline void tooie_bk_branch_commit(volatile struct TooieBkBranch* table, TooieBkWord frame) {
    volatile struct TooieBkBranch* entry;
    TooieBkWord i;
    for (i = 0; i < TOOIE_BK_BRANCH_ENTRIES; i++) {
        entry = &table[i];
        if (!entry->id) {
            continue;
        }
        if (entry->staged_frame == frame && entry->staged_valid) {
            tooie_bk_branch_copy(&entry->committed, &entry->staged);
            entry->committed_valid = 1;
        }
        else {
            entry->committed_valid = 0;
        }
    }
}

/* ---- Policy rules (L01): pure integer rules shared by the guest helpers (bk_pipeline.c tail) and host
 * tests. Float results are IEEE-754 bits in a u32, as the former native seam's v0 transport carried
 * them, so the guest object needs no FP constants. */
#define TOOIE_BK_LOD_DISTANCE_BITS 0x451C4000u          /* 2500.0f: BK GeoCmd8 distance 50, squared */
#define TOOIE_BK_PLAYER_LOD_DISTANCE_BITS 0x42480000u   /* 50.0f: BK lod_patches fixed distance, linear */
#define TOOIE_BK_LOD_ALIAS_SELECTOR 0x607               /* body primary selector, s16 +0x0C */
/* D_80117DD0's resources: ordinary 62A/62B and Dragon 838/839 (tier0/tier1). */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_lod_table_resource(TooieBkWord resource) {
    return resource == 0x62Au || resource == 0x62Bu || resource == 0x838u || resource == 0x839u;
}
/* 94070 940B8: a body with the alias selector and an installed table resource (+0x10C) takes BK's
 * fixed linear distance; every other body keeps EEAD4's distance. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_player_lod_distance_rule(int selector, TooieBkWord resource, TooieBkWord distance) {
    return selector == TOOIE_BK_LOD_ALIAS_SELECTOR && tooie_bk_lod_table_resource(resource) ?
        TOOIE_BK_PLAYER_LOD_DISTANCE_BITS : distance;
}
/* 93F30 in the authenticated 94038 call: map-table tier 1 becomes tier 0 for the alias selector; the form
 * column and the original install path are unchanged. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_player_lod_tier_rule(int selector, TooieBkWord tier) {
    return tier == 1u && selector == TOOIE_BK_LOD_ALIAS_SELECTOR ? 0u : tier;
}
/* BK func_803385BC: a sorted node whose byte +0x21 has bit0 set is one-sided: one advance before its
 * single original child, and no stable-order construction. */
#if defined(TOOIE_BRIDGE_GUEST)
__attribute__((always_inline))
#endif
static inline TooieBkWord tooie_bk_sort_one_sided(TooieBkWord flags) { return flags & 1u; }

#ifdef TOOIE_BRIDGE_GUEST
extern volatile struct TooieBkState tooie_bk_state;
extern volatile struct TooieBkShadow tooie_bk_shadow;
typedef struct TooieRenderBuffers TooieBkBuffers;
/* BK transform_tagging.c helpers. */
u32 tooie_bk_set_model_matrix_group(Gfx** gfx, u32 node, u32 skip_rotation);
void tooie_bk_pop_model_matrix_group(Gfx** gfx);
/* Hook leaves: A7888 frame begin, DF0B0 root begin, DF234 root end. */
void tooie_bk_frame_begin(void);
void tooie_bk_root_begin(u32 buffers, u32 cursor_slot, u32 model);
void tooie_bk_root_end(u32 buffers);
/* Draw boundaries: 80101808 and DE448. */
u32 tooie_bk_actor_draw_begin(u32 actor, u32 model);
u32 tooie_bk_de448_begin(u32 position, u32 model);
void tooie_bk_de448_end(u32 token, u32 buffers);
void tooie_bk_scope_end(u32 token);
/* Bit40 projection, from the model owner's private tooie_model_bit40_projection (patches/model_patches.c),
 * before the projection MUL/NOPUSH: owned projected-shadow decision; projection ID. */
u32 tooie_bk_shadow_project(u32 model);
#endif
#endif
