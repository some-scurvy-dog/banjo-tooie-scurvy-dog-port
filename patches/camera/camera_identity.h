#ifndef TOOIE_BASELINE_CAMERA_IDENTITY_H
#define TOOIE_BASELINE_CAMERA_IDENTITY_H
#ifdef TOOIE_CAMERA_GUEST
#include "common.h"
typedef u32 TooieCameraWord;
#else
#include <stdint.h>
#include <stddef.h>
typedef uint32_t TooieCameraWord;
#endif
/* Two original slots plus three float/list slots per perspective (derived 5/2 arena bound, 0x2EE00), plus the
 * effect allowance below: two Mtx (model and look-at) per added weather draw in each view. Each arena is resident
 * guest storage owned by tooie_camera_matrix (camera_state.c). */
#define TOOIE_CAMERA_MAIN_MATRIX_BYTES (0x2EE00u+TOOIE_BRIDGE_WEATHER_EXTRA_DRAWS*TOOIE_BRIDGE_EFFECT_VIEWS*2u*64u)
#define TOOIE_CAMERA_MAGIC 0x43414D32u
#define TOOIE_CAMERA_LAYOUT 2u
#define TOOIE_CAMERA_STATE_BYTES (sizeof(struct TooieCameraState))
#define TOOIE_CAMERA_RECORDS 8u
#define TOOIE_CAMERA_ID_FIRST 0xA0000000u
#define TOOIE_CAMERA_ID_END 0xB0000000u
/* MAIN pool partition (PC8 R24): original allowance, shared nonplayer bridge ledger, protected
 * primary (32 slot/view entries x 3792) and secondary (64 occurrences x 3312, inactive until
 * qualified) player reserves, the effect allowance, then the camera tail. The lower span excludes the camera tail.
 * Effect allowance (BK graphics_patches.c owns enlarged buffers for the same work): the weather draws above the
 * original capacities (weather_identity.h: rain 300 for 30, leaves 250 for 50) in each of the views with draw
 * identity (bk_pipeline.h TOOIE_BK_VIEW_COUNT; weather_patches.c asserts the match), since each view may draw the
 * effect lists, at 512 bytes per draw, about twice one DE498 model draw's fixed commands with its root group pair;
 * and one 24-byte group pair per emitter particle (particle_patches.c), bounded by the original whole-frame
 * allowance, which holds every view's particle draws, each writing at least its matrix load, geometry call and pop
 * (24 bytes). */
#define TOOIE_BRIDGE_WEATHER_EXTRA_DRAWS ((300u-30u)+(250u-50u))
#define TOOIE_BRIDGE_EFFECT_VIEWS 4u
#define TOOIE_BRIDGE_EFFECT_DRAW_BYTES 512u
#define TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES 0x76C0u
/* Text allowance. Every letter conversion (bk_text.inc: print-buffer and kern letters alike, owned or not) adds at most
 * 344 bytes for its letter (a whole bracket: 168-byte open, 144-byte quad, 32-byte close), and each converted letter
 * is one the original drew into its MAIN list with at least 80 bytes: its 7-command texture load (every font format
 * B62CC and B81CC load) and its 3-command rectangle. The original letters of one construction fit the original MAIN
 * allowance, so its letters convert within 344 bytes per 80 of it; bk_text.inc charges against that cap per
 * construction. Then each HUD slot's alignment, group and restore commands (hud_patches.c, at most 128 bytes for each
 * of the 48 slots). */
#define TOOIE_BRIDGE_TEXT_GLYPH_MAX_BYTES 344u
#define TOOIE_BRIDGE_TEXT_GLYPH_MIN_ORIGINAL_BYTES 80u
#define TOOIE_BRIDGE_TEXT_CONVERTED_BYTES     (TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES/TOOIE_BRIDGE_TEXT_GLYPH_MIN_ORIGINAL_BYTES*TOOIE_BRIDGE_TEXT_GLYPH_MAX_BYTES)
#define TOOIE_BRIDGE_TEXT_BYTES (TOOIE_BRIDGE_TEXT_CONVERTED_BYTES+48u*128u)
/* A graph list can add a 16-byte group, 8-byte identity MUL, 8-byte matrix pop and
 * 8-byte group pop for one original eight-byte display-list call. The world owners
 * precharge up to those 40 bytes for each push on its actual resident buffer. */
#define TOOIE_BRIDGE_WORLD_GROUP_BYTES (5u * TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES)
/* A CPU-edited list or nested model inside a float map draw can suspend and
 * restore two vertex segments, 64 bytes in total. Each has its own original
 * eight-byte list or segment command. Keep that space outside the group budget. */
#define TOOIE_MAP_FLOAT_SWITCH_BYTES (8u * TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES)
#define TOOIE_BRIDGE_WORLD_DRAW_BYTES (TOOIE_BRIDGE_WORLD_GROUP_BYTES + TOOIE_MAP_FLOAT_SWITCH_BYTES)
#define TOOIE_BRIDGE_SHARED_BYTES 6400u
#define TOOIE_BRIDGE_PRIMARY_BYTES (32u*3792u)
#define TOOIE_BRIDGE_SECONDARY_BYTES (64u*3312u)
#define TOOIE_BRIDGE_EFFECT_BYTES (TOOIE_BRIDGE_WEATHER_EXTRA_DRAWS*TOOIE_BRIDGE_EFFECT_VIEWS*TOOIE_BRIDGE_EFFECT_DRAW_BYTES+ \
    TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES)
#define TOOIE_BRIDGE_LOWER_BYTES (TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES+TOOIE_BRIDGE_SHARED_BYTES+ \
    TOOIE_BRIDGE_PRIMARY_BYTES+TOOIE_BRIDGE_SECONDARY_BYTES+TOOIE_BRIDGE_EFFECT_BYTES+TOOIE_BRIDGE_TEXT_BYTES+TOOIE_BRIDGE_WORLD_DRAW_BYTES)
#define TOOIE_CAMERA_M_BYTES (TOOIE_BRIDGE_LOWER_BYTES+TOOIE_CAMERA_EXTRA_BYTES)
#define TOOIE_CAMERA_R_BYTES (TOOIE_BRIDGE_ORIGINAL_MAIN_BYTES+TOOIE_BRIDGE_WORLD_DRAW_BYTES)
#define TOOIE_CAMERA_EXTRA_BYTES 6400u
#define TOOIE_CAMERA_POOL_ALIGN 16u
#define TOOIE_CAMERA_WORLD_INITIAL 1u
#define TOOIE_CAMERA_PRE_WORLD 2u
/* Native authenticated transition call scope; uses the existing role word, no ABI extension.
 * Five views and one fresh-lifetime cut bit. Projection IDs are distinct from model IDs. */
#define TOOIE_CAMERA_TRANSITION_ROLE_FIRST 0x100u
#define TOOIE_CAMERA_TRANSITION_ROLE_SKIP 0x10u
#define TOOIE_CAMERA_TRANSITION_VIEWS 5u
#define TOOIE_CAMERA_TRANSITION_ID_FIRST 0x30070000u
#define TOOIE_CAMERA_TRANSITION_ID_END 0x30070005u
struct TooieCameraRecord {
    TooieCameraWord pointer,birth,revision,valid;
    TooieCameraWord view_id[4],view_scale[4],seen_epoch[4],seen_role[4];
};
struct TooieCameraWrapper {
    TooieCameraWord pointer,owner,handle,state,camera_birth,session;
    TooieCameraWord pending_serial,pending_state,pending_birth,pending_session,valid,mode;
};
struct TooieCameraControl {
    TooieCameraWord magic,layout,epoch,active;
    TooieCameraWord main_base,main_begin,main_end,main_extra;
    TooieCameraWord main_reserve,latch,next_id,next_birth;
    TooieCameraWord next_session,next_serial,backup_depth,role;
};
struct TooieCameraProduction {
    TooieCameraWord matrix,camera,birth,view,revision,scale,id,role;
    TooieCameraWord epoch,valid,policy,source,near_word,far_word,reserved0,reserved1; /* Guest emitters: reserved0 is this production's float block, 0 if none. */
};
struct TooieCameraBackup {
    TooieCameraWord source,destination,birth,revision;
    TooieCameraWord epoch,valid,depth,reserved; /* Guest emitters: reserved is the temporary camera's birth. */
};
struct TooieCameraFill {
    TooieCameraWord base,end,begin,extra,reserve,valid;
    TooieCameraWord epoch,main_saved,slot,latched,closed,reserved;
};
struct TooieCameraHeapPlaceholders {
    TooieCameraWord main0,main1,redirected0,redirected1;
};
struct TooieCameraToken {
    TooieCameraWord slot_base,expected_main,epoch,paid;
};
struct TooieCameraState {
    struct TooieCameraRecord camera[8];
    struct TooieCameraWrapper wrapper[8];
    struct TooieCameraControl control;
    struct TooieCameraProduction saved;
    struct TooieCameraBackup backup;
    struct TooieCameraFill fill[2];
    struct TooieCameraHeapPlaceholders heap;
    struct TooieCameraToken token;
    TooieCameraWord owner_frame;
};
extern struct TooieCameraState tooie_camera_state;
extern unsigned char tooie_camera_main[2][TOOIE_CAMERA_M_BYTES];
extern unsigned char tooie_camera_redirected[2][TOOIE_CAMERA_R_BYTES];
#ifdef TOOIE_CAMERA_GUEST
/* Guest-only: the two resident matrix arenas D_8007BCD8/DC publish, and two words func_8001A324 clears with them.
 * func_8001A3A0 makes no command or matrix heap request (only its two vertex blocks). Native code reads neither. */
extern unsigned char tooie_camera_matrix[2][TOOIE_CAMERA_MAIN_MATRIX_BYTES];
extern TooieCameraWord tooie_camera_matrix_heap[2];
#endif
#if defined(TOOIE_CAMERA_GUEST) && defined(TOOIE_BK_PIPELINE) && TOOIE_BK_PIPELINE
int tooie_camera_main_admitted(void);
#endif
/* The private records and state are compiled together with their consumers. Their offsets and
 * extents are not a native wire ABI; frame reports have an explicit separate shared format. */
#endif
