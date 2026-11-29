/* Ordinary guest-owned Jukebox music volume: whole original providers
 * func_80017404 (music player volume setter) and func_800FB968 (music
 * manager). Gain is applied at the setter's original post boundary; the
 * manager entry requests the original refresh when the host setting
 * generation changes. All other original behaviour is unchanged.
 */
#include "common.h"

#define ORDINARY_MUSIC_PATCH __attribute__((section(".recomp_patch"), noinline))
#define ORDINARY_MUSIC_INLINE static inline __attribute__((always_inline))

enum {
    ORDINARY_MUSIC_TRACK_COUNT = 6,
    ORDINARY_MUSIC_PLAYER_BYTES = 0x274,
    ORDINARY_JUKEBOX_TRACK_COUNT = 47
};

/* Low-level music player record view: D_80079FA0, stride 0x274. */
typedef struct {
    s16 cached_level;          /* +0x000 */
    u8 pad2;                   /* +0x002 */
    u8 flag;                   /* +0x003 */
    u8 pad4[0x1DC];            /* +0x004 */
    u8 sequence_player[0x8E];  /* +0x1E0 */
    u8 pad26E[6];              /* +0x26E */
} OrdinaryMusicPlayer;

/* Manager record view: the public LocalTrack layout of D_801357D0. */
typedef struct {
    f32 delay, elapsed;
    f32 normal_0, normal_1;
    f32 paused_0, paused_1;
    f32 current_0, current_1;
    s32 volume, target;
    s16 track, step;
    u32 mask;
    u8 flag_30, stop_at_zero, pad_32[2], muted, pad_35[0x1B];
} OrdinaryMusicLocalTrack;

_Static_assert(sizeof(void *) == 4 && sizeof(s16) == 2 && sizeof(s32) == 4 &&
               sizeof(u32) == 4 && sizeof(f32) == 4,
               "original guest o32 scalar ABI");
_Static_assert(sizeof(OrdinaryMusicPlayer) == 0x274 &&
               __builtin_offsetof(OrdinaryMusicPlayer, cached_level) == 0 &&
               __builtin_offsetof(OrdinaryMusicPlayer, flag) == 3 &&
               __builtin_offsetof(OrdinaryMusicPlayer, sequence_player) == 0x1E0,
               "low-level music player stride and offsets");
_Static_assert(sizeof(OrdinaryMusicLocalTrack) == 0x50 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, elapsed) == 0x04 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, normal_0) == 0x08 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, paused_0) == 0x10 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, current_0) == 0x18 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, volume) == 0x20 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, target) == 0x24 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, track) == 0x28 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, step) == 0x2A &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, mask) == 0x2C &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, stop_at_zero) == 0x31 &&
               __builtin_offsetof(OrdinaryMusicLocalTrack, muted) == 0x34,
               "manager LocalTrack record extent and offsets");

/* Original data; no extent is claimed beyond the views above. */
extern u8 D_80079FA0[];
extern u8 D_801357D0[];
extern u8 D_801359B0[];

#define ORDINARY_MUSIC_TRACKS ((OrdinaryMusicLocalTrack *)D_801357D0)

/* Native settings transports. */
extern u32 tooie_get_music_volume_percent(void);
extern u32 tooie_get_music_volume_generation(void);

/* Original guest services. */
extern void func_80025ED0(void *, s16);
extern void func_800173B0(u8, s16);
extern void func_80017330(u8);
extern s32 func_80017778(s32);
extern s32 func_800177C4(s32);
extern f32 func_800D8FF8(void);
extern f32 func_800F13F0(f32, f32);
extern s32 func_80090200(void);
extern s32 func_800A5490(void);
extern void func_80017534(u8, f32, f32);
extern void func_800175F0(void);
extern void func_800FDC58(s32);
extern void func_80017EC0(s32);
extern u32 func_800170D4(u8);
extern u32 func_80017070(u8);
extern void func_800FB774(void *);

/* Last consumed host generation; 0 equals the host's initial request generation. */
__attribute__((section(".tooie_ordinary_music_state"), aligned(4)))
u32 tooie_ordinary_music_applied_generation = 0;

/* Current Jukebox track list: chmusicmenu ROM 0x020809D0 (overlay +0x12A0),
 * the entries before its 0x009A sentinel. */
__attribute__((section(".tooie_ordinary_music_tracks"), aligned(2)))
const u16 tooie_ordinary_jukebox_tracks[ORDINARY_JUKEBOX_TRACK_COUNT] = {
    0x32, 0x33, 0x55, 0x39, 0x38, 0x3E, 0x42, 0x48, 0x40, 0x49,
    0x47, 0x4C, 0x45, 0x4B, 0x4F, 0x50, 0x53, 0x3B, 0x52, 0x4E,
    0x3F, 0x63, 0x41, 0x56, 0x57, 0x61, 0x76, 0x75, 0x7E, 0x82,
    0x7A, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x62, 0x7F, 0x5E,
    0x5F, 0x1F, 0x20, 0x65, 0x66, 0x64, 0x54,
};

_Static_assert(sizeof(tooie_ordinary_music_applied_generation) == 4,
               "guest-owned applied generation is unsigned32");
_Static_assert(sizeof(tooie_ordinary_jukebox_tracks) == ORDINARY_JUKEBOX_TRACK_COUNT * sizeof(u16),
               "exact 47-entry Jukebox track table");

ORDINARY_MUSIC_INLINE OrdinaryMusicPlayer *ordinary_music_player(u8 slot) {
    return (OrdinaryMusicPlayer *)(D_80079FA0 + (u32)slot * ORDINARY_MUSIC_PLAYER_BYTES);
}

ORDINARY_MUSIC_INLINE s32 ordinary_music_is_jukebox(s16 track) {
    const u16 id = (u16)track;
    for (u32 i = 0; i < ORDINARY_JUKEBOX_TRACK_COUNT; ++i) {
        if (tooie_ordinary_jukebox_tracks[i] == id) {
            return 1;
        }
    }
    return 0;
}

/* percent is normalized 0..100: signed32 product, truncating divide by 100. */
ORDINARY_MUSIC_INLINE s16 ordinary_music_scale(s16 level, u32 percent) {
    return (s16)(((s32)level * (s32)percent) / 100);
}

/* Whole original setter void(u8, s16). The o32 a0/a1 words are truncated
 * explicitly to the original u8 slot and s16 level. */
ORDINARY_MUSIC_PATCH void func_80017404(u32 slot_word, s32 level_word) {
    const u8 slot = (u8)slot_word;
    const s16 level = (s16)level_word;
    OrdinaryMusicPlayer *const player = ordinary_music_player(slot);
    s16 posted = level;

    player->cached_level = level;
    /* @recomp Jukebox gain at the original post boundary: only the posted level
     * is scaled; the cache above and the housekeeping below keep the original. */
    if (slot < ORDINARY_MUSIC_TRACK_COUNT &&
        ordinary_music_is_jukebox(ORDINARY_MUSIC_TRACKS[slot].track)) {
        posted = ordinary_music_scale(level, tooie_get_music_volume_percent());
    }
    func_80025ED0(player->sequence_player, posted);
    if (player->flag != 0 && level != 0) {
        func_800173B0(slot, level);
        return;
    }
    if (player->flag == 0 && level == 0 && func_80017778(slot) == 0) {
        func_80017330(slot);
    }
}

/* Whole original manager. */
ORDINARY_MUSIC_PATCH void func_800FB968(void) {
    s32 local_0;
    OrdinaryMusicLocalTrack *local_1;
    f32 local_2;
    s32 local_3;
    u32 local_4;
    u32 local_5;
    s32 local_6;
    u32 local_7;
    const u32 requested = tooie_get_music_volume_generation();

    /* @recomp A new host setting generation requests the original refresh;
     * the original manager below decides what that refresh does. */
    if (requested != tooie_ordinary_music_applied_generation) {
        D_801359B0[0] = 1;
        tooie_ordinary_music_applied_generation = requested;
    }

    local_2 = func_800D8FF8();
    local_3 = D_801359B0[1];
    if (func_80090200()) {
        local_3 = func_800A5490();
        D_801359B0[1] = local_3;
    }
    for (local_1 = ORDINARY_MUSIC_TRACKS; local_1 < ORDINARY_MUSIC_TRACKS + 6; local_1++) {
        if (local_1->track < 0) continue;
        local_1->elapsed = func_800F13F0(local_1->elapsed + local_2, 600.0f);
        if (local_1->elapsed > 1.0f && func_80017778(local_1 - ORDINARY_MUSIC_TRACKS)) {
            func_800FB774(local_1);
            continue;
        }
        if (local_3) {
            if (local_1->paused_0 != local_1->current_0 || local_1->paused_1 != local_1->current_1) {
                local_1->current_0 += (local_1->paused_0 - local_1->current_0) * 0.05f;
                local_1->current_1 += (local_1->paused_1 - local_1->current_1) * 0.05f;
                func_80017534(local_1 - ORDINARY_MUSIC_TRACKS, local_1->current_0, local_1->current_1);
            }
        } else {
            if (local_1->normal_0 != local_1->current_0 || local_1->normal_1 != local_1->current_1) {
                local_1->current_0 += (local_1->normal_0 - local_1->current_0) * 0.05f;
                local_1->current_1 += (local_1->normal_1 - local_1->current_1) * 0.05f;
                func_80017534(local_1 - ORDINARY_MUSIC_TRACKS, local_1->current_0, local_1->current_1);
            }
        }
    }
    func_800175F0();
    func_800FDC58(local_3);
    for (local_1 = ORDINARY_MUSIC_TRACKS; local_1 < ORDINARY_MUSIC_TRACKS + 6; local_1++) {
        if (local_1->track < 0) continue;
        local_0 = local_1 - ORDINARY_MUSIC_TRACKS;
        func_80017EC0(local_0);
        local_4 = func_800170D4(local_0);
        local_5 = func_80017070(local_0);
        local_6 = func_800177C4(local_0);
        local_4 &= local_5;
        local_7 = local_1->mask & local_5;
        if ((local_6 && local_7) || (!local_6 && !local_4)) {
            if (local_4 || local_7) {
                func_80017404(local_0, (s16)local_1->volume);
                local_1->muted = 0;
            } else {
                func_80017404(local_0, 0);
                local_1->muted = 1;
            }
        }
    }
    if (!D_801359B0[0]) return;
    D_801359B0[0] = 0;
    for (local_1 = ORDINARY_MUSIC_TRACKS; local_1 < ORDINARY_MUSIC_TRACKS + 6; local_1++) {
        if (local_1->track < 0) continue;
        if (local_1->step) {
            if (local_1->delay > 0.0f) {
                local_1->delay -= func_800D8FF8();
                D_801359B0[0] = 1;
                continue;
            }
            if (local_1->step < 0) {
                local_1->volume += local_1->step;
                if (local_1->stop_at_zero && !local_1->target && local_1->volume <= 0) {
                    func_800FB774(local_1);
                    continue;
                } else {
                    if (local_1->target >= local_1->volume) {
                        local_1->volume = local_1->target;
                        local_1->step = 0;
                    } else {
                        D_801359B0[0] = 1;
                    }
                    if (!local_1->muted) func_80017404(local_1 - ORDINARY_MUSIC_TRACKS, (s16)local_1->volume);
                }
                continue;
            }
            if (local_1->volume < local_1->target) {
                if (!local_1->volume) local_1->elapsed = 0.0f;
                local_1->volume += local_1->step;
                if (local_1->volume >= local_1->target) {
                    local_1->volume = local_1->target;
                    local_1->step = 0;
                } else {
                    D_801359B0[0] = 1;
                }
                if (!local_1->muted) func_80017404(local_1 - ORDINARY_MUSIC_TRACKS, (s16)local_1->volume);
                continue;
            }
            local_1->step = 0;
        }
    }
}
