/* The command pools and matrix arenas are resident; only the two vertex blocks are heap allocations. */
#include "camera_internal_02.h"
void *heap_alloc(s32);
u32 heap_free(void *);
u32 func_8001A570(void);
u32 func_800A9800(void);
u32 func_8001A63C(void);
extern volatile u32 D_8007BCD0,D_8007BCD4,D_8007BCD8,D_8007BCDC,D_8007BCE0,D_8007BCE4;
extern volatile s16 D_8007BEDA;
extern volatile u8 D_801282E0[];
extern volatile u8 D_8011A760[],D_8011A7C0[];
s32 func_800EA05C(void);
u32 func_800B5680(s32);
u32 func_800EF410(void *, void *);
f32 func_800EEAA4(void *, void *);
u32 func_800EFA20(void *, void *, f32);
u32 func_800EE7F8(void *, void *);
/* File-local checked view of one redirected configuration row: A7 src/core2/1E95F80.c:3 LocalEntry.
   The rows remain the original D_8011A760..D_8011A7C0 references; none are defined or copied here. */
struct CamRedirectedConfigView {
    s16 map;
    s16 value;
    s16 mode;
    s16 enabled;
    f32 origin[3];
    f32 normal[3];
};
_Static_assert(sizeof(s16) == 2 && sizeof(u32) == 4 && sizeof(f32) == 4, "redirected o32 scalar ABI");
_Static_assert(sizeof(struct CamRedirectedConfigView) == 0x20, "redirected config row stride");
_Static_assert(__builtin_offsetof(struct CamRedirectedConfigView, map) == 0x00 &&
               sizeof(((struct CamRedirectedConfigView *)0)->map) == 2, "config map");
_Static_assert(__builtin_offsetof(struct CamRedirectedConfigView, value) == 0x02 &&
               sizeof(((struct CamRedirectedConfigView *)0)->value) == 2, "config value");
_Static_assert(__builtin_offsetof(struct CamRedirectedConfigView, mode) == 0x04 &&
               sizeof(((struct CamRedirectedConfigView *)0)->mode) == 2, "config mode");
_Static_assert(__builtin_offsetof(struct CamRedirectedConfigView, enabled) == 0x06 &&
               sizeof(((struct CamRedirectedConfigView *)0)->enabled) == 2, "config enabled");
_Static_assert(__builtin_offsetof(struct CamRedirectedConfigView, origin) == 0x08 &&
               __builtin_offsetof(struct CamRedirectedConfigView, origin[1]) == 0x0C &&
               sizeof(((struct CamRedirectedConfigView *)0)->origin) == 12, "config origin");
_Static_assert(__builtin_offsetof(struct CamRedirectedConfigView, normal) == 0x14 &&
               sizeof(((struct CamRedirectedConfigView *)0)->normal) == 12, "config normal");
/* File-local checked consumed PREFIX of redirected state D_801282E0: A7 src/core2/1E95F80.c:4,
   corroborated by its original aliases D_801282ED, D_801282F4, D_80128324, D_80128338, D_80128378
   and D_80128384. 0xB0 bounds only this declared prefix, not the global's allocation; later public
   padding is not copied and unknown fields keep offset names. */
struct CamRedirectedStatePrefix {
    u32 command_buffers[2];  /* +0x00/+0x04 guest pointers to the published resident pools */
    u32 unknown_08;          /* guest pointer-width slot; not accessed here */
    u8 unknown_0C;
    u8 flag_0D;              /* set by configure, tested and cleared by free */
    u8 flag_0E;
    u8 flag_0F;
    u8 flag_10;
    u8 mode_11;
    s16 value_12;
    f32 matrix[4][4];        /* +0x14..+0x53 (D_801282F4) */
    u8 unknown_54[4];        /* first four bytes of public pad54 */
    Mtx converted_matrix;    /* +0x58 (D_80128338) */
    f32 origin_98[3];        /* +0x98 (D_80128378) */
    f32 normal_A4[3];        /* +0xA4 (D_80128384) */
};
_Static_assert(sizeof(Mtx) == 0x40, "Mtx ABI");
_Static_assert(sizeof(struct CamRedirectedStatePrefix) == 0xB0, "redirected consumed prefix only");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, command_buffers) == 0x00 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->command_buffers) == 8 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->command_buffers[0]) == 4, "redirected buffers");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, unknown_08) == 0x08 &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, unknown_0C) == 0x0C, "redirected unknowns");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, flag_0D) == 0x0D &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, flag_0E) == 0x0E &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, flag_0F) == 0x0F &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, flag_10) == 0x10 &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, mode_11) == 0x11 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->flag_0D) == 1 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->flag_0E) == 1 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->flag_0F) == 1 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->flag_10) == 1 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->mode_11) == 1, "redirected flag bytes");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, value_12) == 0x12 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->value_12) == 2, "redirected value_12");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, matrix) == 0x14 &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, matrix[2][3]) == 0x40 &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, matrix[3][0]) == 0x44 &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, matrix[3][3]) == 0x50 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->matrix) == 0x40, "redirected matrix");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, unknown_54) == 0x54 &&
               __builtin_offsetof(struct CamRedirectedStatePrefix, converted_matrix) == 0x58, "redirected converted matrix");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, origin_98) == 0x98 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->origin_98) == 12, "redirected origin_98");
_Static_assert(__builtin_offsetof(struct CamRedirectedStatePrefix, normal_A4) == 0xA4 &&
               sizeof(((struct CamRedirectedStatePrefix *)0)->normal_A4) == 12, "redirected normal_A4");
/* A slot owns a heap free only when its published pointer differs from its resident storage. */
CAM_INLINE void cam_free_unless(u32 pointer,u32 resident) {
    if(pointer!=resident) heap_free((void *)pointer);
}
CAM_PATCH u32 func_8001A3A0(void) {
    if (!D_8007BCD0) {
        /* Publish both resident pool and matrix slots. */
        D_8007BCD0 = (u32)&tooie_camera_main[0][0];
        D_8007BCD4 = (u32)&tooie_camera_main[1][0];
        D_8007BCD8 = (u32)&tooie_camera_matrix[0][0];
        D_8007BCDC = (u32)&tooie_camera_matrix[1][0];
        D_8007BCE0 = (u32)heap_alloc(0x1AE0);
        D_8007BCE4 = (u32)heap_alloc(0x1AE0);
        func_8001A570();
    }
    D_8007BEDA = 0;
    return func_800A9800();
}
CAM_PATCH u32 func_8001A324(void) {
    u32 pointer = D_8007BCD0;

    if (pointer) {
        /* @recomp Preserve ordinary foreign frees and release both live vertex blocks. */
        cam_free_unless(pointer, (u32)&tooie_camera_main[0][0]);
        cam_free_unless(D_8007BCD4, (u32)&tooie_camera_main[1][0]);
        cam_free_unless(D_8007BCD8, (u32)&tooie_camera_matrix[0][0]);
        cam_free_unless(D_8007BCDC, (u32)&tooie_camera_matrix[1][0]);
        heap_free((void *)D_8007BCE0);
        heap_free((void *)D_8007BCE4);
        /* @recomp Original D_8007BCD0 clear, then private heap and control ownership are dropped. */
        D_8007BCD0 = 0;
        CAM_STATE.heap.main0 = 0;
        CAM_STATE.heap.main1 = 0;
        tooie_camera_matrix_heap[0] = 0;
        tooie_camera_matrix_heap[1] = 0;
        CAM_STATE.control.active = 0;
    }
    return func_8001A63C();
}
CAM_PATCH u32 func_800BC690(void) {
    s32 map = func_800EA05C();
    volatile struct CamRedirectedConfigView *config_entry =
        (volatile struct CamRedirectedConfigView *)D_8011A760;
    volatile struct CamRedirectedConfigView *const config_end =
        (volatile struct CamRedirectedConfigView *)D_8011A7C0;
    volatile struct CamRedirectedStatePrefix *redirected =
        (volatile struct CamRedirectedStatePrefix *)D_801282E0;
    f32 normal[3], x, y, z, negative_y, negative_z, twice_negative_y;
    /* Volatile scratch keeps the intentional intermediate f32 rounding and order. */
    volatile f32 twice_negative_z, twice_negative_x, zero;

    while (config_entry != config_end) {
        if (map == config_entry->map) {
            break;
        }
        config_entry++; /* asserted 0x20-byte row stride */
    }
    if (config_entry == config_end) {
        return (u32)map;
    }
    if (config_entry->enabled) {
        func_800B5680((s32)config_entry->origin[1]);
    }
    {
        s16 config_value = config_entry->value;
        s16 config_mode = config_entry->mode;
        redirected->flag_0D = 1;
        redirected->flag_10 = 1;
        redirected->flag_0E = 0;
        redirected->flag_0F = 0;
        redirected->value_12 = config_value;
        redirected->mode_11 = (u8)config_mode;
    }
    /* @recomp Publish both resident redirected pools. */
    redirected->command_buffers[0] = (u32)&tooie_camera_redirected[0][0];
    redirected->command_buffers[1] = (u32)&tooie_camera_redirected[1][0];
    func_800EF410(normal, (void *)config_entry->normal);
    x = normal[0];
    y = normal[1];
    z = normal[2];
    negative_y = -y;
    negative_z = -z;
    twice_negative_y = negative_y + negative_y;
    /* matrix[row][column] is +0x14 + 0x10*row + 4*column; store order and rounding are unchanged. */
    redirected->matrix[0][0] = 1.f - x * (x + x);
    redirected->matrix[1][0] = x * twice_negative_y;
    twice_negative_z = negative_z + negative_z;
    twice_negative_x = -x;
    redirected->matrix[2][0] = x * twice_negative_z;
    twice_negative_x = twice_negative_x + twice_negative_x;
    redirected->matrix[0][1] = y * twice_negative_x;
    redirected->matrix[1][1] = 1.f - y * (y + y);
    redirected->matrix[2][1] = y * twice_negative_z;
    redirected->matrix[0][2] = z * twice_negative_x;
    redirected->matrix[1][2] = z * twice_negative_y;
    redirected->matrix[2][3] = 0.f;
    zero = redirected->matrix[2][3];
    redirected->matrix[2][2] = 1.f - z * (z + z);
    redirected->matrix[0][3] = zero;
    redirected->matrix[1][3] = zero;
    {
        f32 distance = func_800EEAA4((void *)config_entry->origin, normal);
        func_800EFA20((void *)&redirected->matrix[3][0], normal, distance + distance);
    }
    redirected->matrix[3][3] = 1.f;
    guMtxF2L((f32(*)[4])redirected->matrix, (Mtx *)&redirected->converted_matrix);
    func_800EE7F8((void *)redirected->normal_A4, normal);
    return func_800EE7F8((void *)redirected->origin_98, (void *)config_entry->origin);
}
CAM_PATCH u32 func_800BC8A0(void) {
    volatile struct CamRedirectedStatePrefix *redirected =
        (volatile struct CamRedirectedStatePrefix *)D_801282E0;

    if (redirected->flag_0D) {
        /* @recomp Skip the published resident addresses; after the original clears,
           drop private heap, fill and paid-token state. */
        cam_free_unless(redirected->command_buffers[0], (u32)&tooie_camera_redirected[0][0]);
        cam_free_unless(redirected->command_buffers[1], (u32)&tooie_camera_redirected[1][0]);
        redirected->command_buffers[1] = 0;
        redirected->command_buffers[0] = 0;
        redirected->flag_0D = 0;
        CAM_STATE.heap.redirected0 = 0;
        CAM_STATE.heap.redirected1 = 0;
        CAM_STATE.fill[0].valid = 0;
        CAM_STATE.fill[1].valid = 0;
        CAM_STATE.token.paid = 0;
    }
    return (u32)redirected;
}
