/* Source-defined projection producers and saved-camera scope. Remaining emitters appended in a new revision. */
#include "camera_internal_02.h"
extern volatile u32 D_8012D500,D_8012D504,D_8012D554,D_8012D558;
void* func_800CA334(void);u32 func_800CA314(void*,void*);u32 func_800CA364(void*);
CAM_INLINE void cam_backup_begin(u32 source,u32 destination) {
    struct TooieCameraBackup* backup = &CAM_STATE.backup;
    struct TooieCameraRecord* source_record = cam_find(source);
    struct TooieCameraRecord* destination_record;
    u32 depth = CAM_STATE.control.backup_depth;

    if (depth) {
        backup->valid = 0;
        if (CAM_STATE.control.active) CAM_STATE.control.latch = 1;
        if (depth != 0xFFFFFFFFu) CAM_STATE.control.backup_depth = depth + 1u;
        return;
    }

    CAM_STATE.control.backup_depth = 1;
    backup->source = source;
    backup->destination = destination;
    backup->epoch = CAM_STATE.control.epoch;
    backup->depth = 1;
    backup->valid = 0;
    destination_record = cam_find(destination);
    if (source_record && destination_record) {
        backup->birth = source_record->birth;
        backup->revision = source_record->revision;
        backup->reserved = destination_record->birth;
        backup->valid = 1;
    }
}
CAM_INLINE void cam_backup_validate(u32 source,u32 destination) {
    struct TooieCameraBackup* backup = &CAM_STATE.backup;
    struct TooieCameraRecord* source_record = cam_find(source);
    struct TooieCameraRecord* destination_record = cam_find(destination);

    if (CAM_STATE.control.backup_depth != 1u || !backup->valid || backup->source != source ||
        backup->destination != destination || !source_record ||
        source_record->birth != backup->birth || source_record->revision != backup->revision ||
        !destination_record || destination_record->birth != backup->reserved ||
        destination_record->revision != 0u) {
        backup->valid = 0;
        if (CAM_STATE.control.active) CAM_STATE.control.latch = 1;
    }
}
CAM_PATCH u32 func_800E41CC(void) {
    u32 temporary = (u32)func_800CA334();
    u32 source;

    D_8012D504 = temporary;
    /* @recomp Begin the backup identity before the original copy into the temporary. */
    source = D_8012D500;
    cam_backup_begin(source, temporary);
    return func_800CA314((void*)temporary, (void*)source);
}
CAM_PATCH u32 func_800E4208(void) {
    u32 destination = D_8012D500;
    u32 source = D_8012D504;
    u32 result;

    /* @recomp Validate the backup before the original restore copy; after the original
       free, retire the private backup and its depth. */
    cam_backup_validate(destination, source);
    func_800CA314((void*)destination, (void*)source);
    result = func_800CA364((void*)D_8012D504);
    D_8012D504 = 0;
    CAM_STATE.backup.valid = 0;
    if (CAM_STATE.control.backup_depth) CAM_STATE.control.backup_depth--;
    return result;
}
CAM_PATCH u32 func_800E4628(void) {
    /* @recomp Invalidate the saved production and its float block (camera_float.h) alongside the
       original saved-matrix reset. */
    D_8012D554 = 0;
    D_8012D558 = 0;
    CAM_STATE.saved.valid = 0;
    CAM_STATE.saved.reserved0 = 0;
    return (u32)&D_8012D554;
}

#include "camera_projection_internal_04.h"
extern s16 widescreen_enabled; /* Original gfx.h declaration, no new variable. */
void func_800CA7E4(u32,void*);u32 func_800CB124(u32,void*);f32 func_800CA6E8(u32);
void func_800E443C(void*,void*,f32);s32 func_80018BC4(void);void mlMtxApply(Mtx*);
/* BK float camera route (camera_float.h). CA7AC returns camera+0xA4, the affine R E443C consumes;
   D_8007BCD8/DC are the two TOOIE_CAMERA_MAIN_MATRIX_BYTES Mtx arenas camera_pools.c allocates per D_8007BEDA. */
#include "camera_float.h"
void* func_800CA7AC(u32);
extern volatile u32 D_8007BCD8[2],D_8007BCF0;extern volatile s16 D_8007BEDA;
#if defined(TOOIE_BASELINE_HOST) && TOOIE_BASELINE_HOST
#include "widescreen_settings_abi.h"
#include "camera_aspect.h"
void func_800A8A04(s32 view,s32* x,s32* y,s32* width,s32* height);
extern f32 D_80041710; /* The game's own widescreen multiplier (original func_80015D14). */
#define CAM_HOST_WIDTH (TOOIE_WIDESCREEN_SETTINGS_ACTIVE|TOOIE_WIDESCREEN_SETTINGS_ENABLED)
CAM_INLINE u32 cam_positive_finite(f32 value){
    u32 word=cam_float_word(value);
    return !(word&0x80000000u) && word && word<0x7F800000u;
}
/* @recomp The anamorphic class: the game's effective widescreen mode with host width, for a participating view. The
 * game's widescreen mode squeezes every view by D_80041710 for a 16:9 television's stretch; with host width no stretch
 * follows. RT64 places a full-width view by AUTO (4:3 content to the host target) and any narrower view at its original
 * physical width (framebuffer_renderer screenScale.x = originalWidth / wideWidth; projection_processor skips AUTO), so
 * on every view the net physical X factor of the game's own projection is 1 and the squeeze D must be cancelled. Used
 * by the perspective raster owner, the two anamorphic ortho owners here and DF944's spread (ui_model_patches.c).
 * Without host width the host publishes 4:3 or Original and the original anamorphic image stays. */
__attribute__((noinline)) u32 tooie_camera_wide_anamorphic(void) {
    s32 view = (s32)D_80127674;

    return widescreen_enabled && (tooie_get_latched_widescreen_settings() & CAM_HOST_WIDTH) == CAM_HOST_WIDTH &&
           view >= 0 && view < 5 && cam_positive_finite(D_80041710);
}
/* @recomp The presentation class: the anamorphic class in the current view's full-width horizontal original viewport,
 * which AUTO widens to the host target (presentation_config.cpp reconcile_aspect publishes it). Only here does content
 * extend beyond the game's own 16:9 width: DF944's extra spread (ui_model_patches.c) and the transition mask coverage
 * (transition_patches.c). Narrow and inset views keep their original rectangles. */
__attribute__((noinline)) u32 tooie_camera_wide_presentation(void) {
    s32 view = (s32)D_80127674, x, y, width, height;

    if (!tooie_camera_wide_anamorphic()) {
        return 0;
    }
    func_800A8A04(view, &x, &y, &width, &height);
    return x == 0 && width == 304 && y >= 0 && height > 0 && height <= 228 - y && width > height;
}
/* @recomp The one raster aspect owner (BK: the game's camera inputs stay original; RT64 widens the raster). The game's
 * view aspect is the viewport ratio times D_80041710 in its widescreen mode. In the anamorphic class this fresh CB124
 * raster copy cancels that one factor; RT64 AUTO then widens a full-width view and places a narrower one unstretched,
 * for every production of the view, camera effects included. The game's FOV, culling planes, aim and sprites keep the
 * game's own values. */
CAM_INLINE void cam_unwiden_raster(f32 projection[4][4]) {
    u32 row;

    if (!tooie_camera_wide_anamorphic()) return;
    for (row = 0; row < 4u; row++) {
        projection[row][0] *= D_80041710;
    }
}
/* Original D_8012D470+0x23 (D493): only the reticle route sets it (E24CC)
 * before E30E0, and E2E48's sole return clears it (E22F0->E23A4). */
extern volatile u8 D_8012D470[];
#endif
struct TooieCameraGraphics {volatile u32 gfx,mtx;};
_Static_assert(sizeof(struct TooieCameraGraphics)==8,"original two-pointer graphics ABI");
/* @recomp BK float camera route (camera_float.h) for one normal WORLD production in the MAIN
   context (0x80127658, arena D_8007BCD8[D_8007BEDA]) whose group was emitted, so the extended
   GBI is enabled ahead of it. Its block takes the arena slots after the production's two original
   matrices and lives exactly as long as they do. Redirected fills (D_8012D508), PRE and other
   roles, other contexts, a full arena or a refused input keep the original fixed LOAD. */
CAM_INLINE u32 cam_float_production(struct TooieCameraGraphics* graphics,u32 grouped,u32 block,
    f32 projection[4][4],const f32 translation[3],f32 scale){
    u32 index = (u32)(s32)D_8007BEDA;
    u32 base;

    if (!grouped || D_8012D508 || CAM_STATE.control.role != TOOIE_CAMERA_WORLD_INITIAL ||
        (u32)graphics != 0x80127658u || index > 1u || D_8007BCF0) {
        return 0;
    }
    base = D_8007BCD8[index];

    /* Ordinary arena only; alternate matrices retain the complete original fixed route.
       Validate owned extent before subtraction, then reserve aligned production slots. */
    if (base < 0x80000000u || base > 0x81000000u - TOOIE_CAMERA_MAIN_MATRIX_BYTES ||
        (base & 7u)) {
        return 0;
    }
    if (block < base || ((block - base) & 63u) ||
        block - base > TOOIE_CAMERA_MAIN_MATRIX_BYTES - TOOIE_CAMERA_FLOAT_BYTES) {
        return 0;
    }
    if (!cam_float_build((volatile struct TooieCameraFloat*)block,
                         block + 0x80000000u,
                         &projection[0][0],
                         (const volatile f32*)func_800CA7AC(D_8012D500),
                         translation,
                         scale)) {
        return 0u;
    }
    return block;
}
CAM_PATCH u32 func_800E44FC(struct TooieCameraGraphics* graphics){
    f32 projection[4][4], translation[3], scale;
    u32 normalization, cursor, matrix, camera, id, result, floats;

    func_800CA7E4(D_8012D500, translation);
    normalization = func_800CB124(D_8012D500, projection);
    /* gSPPerspNormalize */
    cursor = graphics->gfx;
    graphics->gfx = cursor + 8u;
    *(volatile u32*)(cursor + 4u) = normalization;
    *(volatile u32*)cursor = 0xDB0E0000u;
    /* @recomp HOST only: the raster aspect owner, after the original CB124 and before the original matrix
       services consume the copy. */
#if defined(TOOIE_BASELINE_HOST) && TOOIE_BASELINE_HOST
    cam_unwiden_raster(projection);
#endif

    scale = func_800CA6E8(D_8012D500);
    func_800E443C(projection, translation, scale);
    if (func_80018BC4()) {
        scale = func_800CA6E8(D_8012D500);
        scale = scale + scale;
        func_800E443C(projection, translation, scale);
    }
    mlMtxApply((Mtx*)graphics->mtx);
    matrix = graphics->mtx;
    camera = D_8012D500;
    /* @recomp Capture the camera production and emit its public policy, including PRE
       admission/commit; the original matrix writes follow. */
#if TOOIE_PRE_BACKGROUND
    {
        u32 before = graphics->gfx;
        u32 pre_mask = 0;

        if (CAM_STATE.control.role == TOOIE_CAMERA_PRE_WORLD) {
            pre_mask = cam_pre_admit((u32)graphics, before);
        }

        id = cam_capture_perspective(matrix, camera, cam_float_word(scale), 0x800E4598u, pre_mask);
        cursor = cam_projection_policy(before, id, CAM_STATE.saved.policy);

        if (CAM_STATE.control.role == TOOIE_CAMERA_PRE_WORLD) {
            cam_pre_commit(before, cursor, pre_mask, id);
        }
    }
#else
    id=cam_capture_perspective(matrix,camera,cam_float_word(scale),0x800E4598u,0);
    cursor=cam_projection_policy(graphics->gfx,id,CAM_STATE.saved.policy);
#endif
    /* @recomp BK route: a WORLD production with a float block calls its LOAD P / MUL V list in the
       8 bytes of the original projection LOAD; D_8012D558 and the fixed product stay original. */
    floats=cam_float_production(graphics,cursor!=graphics->gfx,matrix+128u,projection,translation,scale);
    graphics->gfx = cursor + 8u;
    if (floats) {
        /* gSPDisplayList */
        *(volatile u32*)cursor = 0xDE000000u;
        *(volatile u32*)(cursor + 4u) = floats + TOOIE_CAMERA_FLOAT_COMMANDS + 0x80000000u;
        CAM_STATE.saved.reserved0 = floats;
    } else {
        /* gSPMatrix PROJECTION|LOAD|NOPUSH */
        *(volatile u32*)cursor = 0xDA380007u;
        *(volatile u32*)(cursor + 4u) = graphics->mtx + 0x80000000u;
    }
    matrix = graphics->mtx;
    graphics->mtx = matrix + 64u;
    D_8012D558 = matrix;

    guMtxIdent((Mtx*)graphics->mtx);
    __asm__ volatile("move %0,$2":"=r"(result)::"memory");
    /* gSPMatrix MODELVIEW|LOAD|NOPUSH */
    cursor = graphics->gfx;
    graphics->gfx = cursor + 8u;
    *(volatile u32*)cursor = 0xDA380003u;
    *(volatile u32*)(cursor + 4u) = graphics->mtx + 0x80000000u;
    matrix = graphics->mtx;
    graphics->mtx = matrix + 64u;
    /* @recomp The float block owns the next TOOIE_CAMERA_FLOAT_BYTES of the arena. */
    if (floats) graphics->mtx = matrix + 64u + TOOIE_CAMERA_FLOAT_BYTES;
    return result;
}
/* @recomp Float ortho uses the current resident matrix row independently of graphics-list
 * redirection or camera identity. The caller has checked all four slots before writing any. */
CAM_INLINE u32 cam_ortho_production(u32 space,u32 block,f32 left,f32 right){
    if (space != TOOIE_CAMERA_ORTHO_READY) return 0;
    if (!cam_ortho_build((volatile struct TooieCameraOrtho*)block, block + 0x80000000u,
                         left, right, -456.f, 456.f, -50.f, 50.f, 1.f)) return 0;
    return block;
}
void tooie_bridge_required_stop(u32 site);
CAM_PATCH u32 func_800E42F0(struct TooieCameraGraphics* graphics,s32 use_widescreen){
    u32 cursor = graphics->gfx;
    u32 matrix = graphics->mtx;
    u32 result, space, floats;
    f32 left, right;
#if defined(TOOIE_BASELINE_HOST) && TOOIE_BASELINE_HOST
    /* @recomp In the anamorphic class no television stretch follows (see tooie_camera_wide_anamorphic), so the two
     * anamorphic ortho classes cancel the game's factor D in their bounds, as the raster owner does for the world:
     *   wide=1 (DF944, the only loader): the original 810 bounds (608*D truncated) become 810/D; DF944's translation
     *     spread is reconciled to the same placement (ui_model_patches.c), so its elements keep the original wide
     *     geometry and view-relative positions on full-width and narrower views alike;
     *   the reticle route (D_8012D470+0x23, wide=0): E2DF0 scales it by (4/3)/view, which contains 1/D, for both its
     *     centre (E30E0) and its size (E2E48); 608/D bounds cancel that for anchor and size alike.
     * Outside the class, and for direct wide=0 owners and fills, the original bounds stay. */
    u32 anamorphic = tooie_camera_wide_anamorphic();
    f32 half = 608.f;

    if (use_widescreen && widescreen_enabled) {
        half = anamorphic ? tooie_aspect_wide_half_width(D_80041710) : 810.f;
    } else if (anamorphic && D_8012D470[0x23]) {
        half = tooie_aspect_reticle_half_width(D_80041710);
    }
    /* @recomp A side-pinned HUD item (hud_patches.c, BK hud_transform_tagging.c) moves its bounds so AUTO puts the
     * 4:3 content's left or right edge on the screen's edge; its rectangles take the matching gEXSetRectAlign. */
    if (tooie_hud_item_pin != 0 && tooie_camera_wide_presentation()) {
        f32 shift = tooie_aspect_hud_pin_shift(half, tooie_get_latched_widescreen_settings());

        if (tooie_hud_item_pin > 0) {
            shift = -shift;
        }
        left = -half + shift;
        right = half + shift;
    } else {
        left = -half;
        right = half;
    }
#else
    if (use_widescreen && widescreen_enabled) {
        left = -810.f;
        right = 810.f;
    } else {
        left = -608.f;
        right = 608.f;
    }
#endif
    /* @recomp Repeated UI/text calls each need four slots. Test the real arena before guOrtho,
     * guMtxIdent or the float writer can touch it; the aggregate construction-end check remains. */
    space = cam_ortho_admit(matrix, (u32)(s32)D_8007BEDA,
        (u32)&tooie_camera_matrix[0][0], (u32)&tooie_camera_matrix[1][0]);
    if (space == TOOIE_CAMERA_ORTHO_NO_SPACE) {
        tooie_bridge_required_stop(8u); /* existing matrix-overflow service */
        return cursor; /* also no writes if a test service returns */
    }
    guOrtho((Mtx*)matrix,left,right,-456.f,456.f,-50.f,50.f,1.f);
    /* @recomp Public AUTO ortho policy remains independent of the float storage decision. */
    cursor = cam_projection_policy(cursor, 0xFFFFFFFFu, CAM_POLICY_AUTO);
    /* The fixed side copy and identity keep their original slots. Unowned external storage
     * retains the two-slot compatibility route; no selected resident call depends on grouping. */
    floats = cam_ortho_production(space, matrix + 128u, left, right);
    floats = cam_ortho_command((volatile u32*)cursor, matrix, floats);
    matrix += 64u;
    cursor += 8u;
    D_8012D554 = matrix - 64u;

    guMtxIdent((Mtx*)matrix);
    result = cursor;
    /* gSPMatrix MODELVIEW|LOAD|NOPUSH */
    *(volatile u32*)cursor = 0xDA380003u;
    *(volatile u32*)(cursor + 4u) = matrix + 0x80000000u;
    graphics->gfx = cursor + 8u;
    /* @recomp The float block owns the next TOOIE_CAMERA_ORTHO_BYTES of the arena. */
    graphics->mtx = matrix + 64u + floats;
    return result;
}
CAM_PATCH u32 func_800E4640(volatile u32* gfx){
    struct TooieCameraProduction* saved_production;
    u32 result, cursor, id, flags, floats;
    __asm__ volatile("move %0,$2":"=r"(result)::"memory");
    if (D_8012D508) {
        cursor = *gfx;
        *gfx = cursor + 8u;
        /* gSPDisplayList */
        *(volatile u32*)(cursor + 4u) = 0x08000000u;
        *(volatile u32*)cursor = 0xDE000000u;
        return result;
    }
    /* @recomp Validate the saved production and epoch, then emit its restore policy outside
       fixed-list scope; the segmented branch above is original. That production's own float block
       (camera_float.h) is restored by calling its list in the 8 bytes of the original fixed LOAD,
       so MAIN, fills and the 48-byte fixed-list slots (camera_replay.c) keep their sizes;
       otherwise the original LOAD of D_8012D558. */
    saved_production = &CAM_STATE.saved;
    id = 0;
    flags = CAM_POLICY_IGNORE;
    floats = 0;
    if (saved_production->valid && saved_production->matrix == D_8012D558 &&
        saved_production->epoch == CAM_STATE.control.epoch) {
        id = saved_production->id;
        flags = saved_production->policy;
        floats = saved_production->reserved0;
    }

    cursor = *gfx;
    if (!(CAM_STATE.control.role & TOOIE_CAMERA_FIXED_LIST_SCOPE))
        cursor = cam_projection_policy(cursor, id, flags);
    *gfx = cursor + 8u;
    if (floats) {
        /* gSPDisplayList */
        *(volatile u32*)cursor = 0xDE000000u;
        *(volatile u32*)(cursor + 4u) = floats + TOOIE_CAMERA_FLOAT_COMMANDS + 0x80000000u;
    } else {
        /* gSPMatrix PROJECTION|LOAD|NOPUSH */
        *(volatile u32*)cursor = 0xDA380007u;
        *(volatile u32*)(cursor + 4u) = D_8012D558 + 0x80000000u;
    }
    return result;
}
extern volatile s16 D_80132DCC;extern volatile u32 D_80127EF4;
struct TooieCameraGraphics* func_800A7180(void);
void func_800BE9B0(void);void func_800BFD6C(struct TooieCameraGraphics*,u32);void func_800D2A44(void*);
u32 func_800BC8F8(void*);void func_800BE9E4(void*);void func_800BD594(void*);
void func_800EB51C(s32,void*);void func_800F5008(void*);void func_800B525C(void*);
s32 func_800BF3E4(void);void func_800BEA24(void*);void func_800B7BB0(void);
void func_800F50D0(void*);void func_800B52EC(void*);u32 func_800BC948(void*);
void _sufade_entrypoint_1(void*);void func_800A8EF0(void*,u32);u32 func_800F51CC(void);
CAM_PATCH u32 func_800E9F20(u32 arg0,u32 arg1){
    struct TooieCameraGraphics* graphics = func_800A7180();
    u32 role, result;

    (void)arg1;
    /* @recomp Scope WORLD/PRE roles around the original producers, and prepay the redirected
       replay (cam_precharge_replay) before the original redirected-list work. */
    if (!D_80132DCC) {
        role = CAM_STATE.control.role;
        CAM_STATE.control.role = TOOIE_CAMERA_WORLD_INITIAL;
        result = func_800E44FC(graphics);
        CAM_STATE.control.role = role;
        return result;
    }

    func_800BE9B0();

    role = CAM_STATE.control.role;
    CAM_STATE.control.role = TOOIE_CAMERA_PRE_WORLD;
    func_800BFD6C(graphics, arg0);
    CAM_STATE.control.role = role;

    role = CAM_STATE.control.role;
    CAM_STATE.control.role = TOOIE_CAMERA_WORLD_INITIAL;
    func_800E44FC(graphics);
    CAM_STATE.control.role = role;

    func_800D2A44(graphics);
    graphics->gfx = cam_precharge_replay(graphics->gfx);
    func_800BC8F8(graphics);
    func_800BE9E4(graphics);
    func_800BD594(graphics);
    func_800EB51C(1, graphics);
    func_800EB51C(5, graphics);
    func_800F5008(graphics);
    func_800EB51C(0, graphics);
    func_800B525C(graphics);
    if (func_800BF3E4()) func_800BEA24(graphics);
    func_800B7BB0();
    func_800F50D0(graphics);
    func_800EB51C(2, graphics);
    func_800B52EC(graphics);
    func_800BC948(graphics);
    func_800EB51C(6, graphics);
    if (D_80127EF4) _sufade_entrypoint_1(graphics);
    func_800A8EF0(graphics, arg0);
    return func_800F51CC();
}
