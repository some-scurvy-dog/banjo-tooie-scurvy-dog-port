#ifndef TOOIE_CAMERA_FLOAT_H
#define TOOIE_CAMERA_FLOAT_H
/* BK float camera route for Tooie WORLD productions (six-F4 issues 2/3).
 *
 * Adapted from BanjoRecomp dbd52154bc1e00e56867b1fac94a8f907052f41b
 * patches/camera_transform_tagging.c viewport_setRenderPerspectiveMatrix: BK LOADs a pure
 * perspective into PROJECTION and MULs affine rotations after it, so RT64 RSP::matrixCommon files
 * the first as projection (isMatrixViewProj false) and the MULs as view (isMatrixAffine, not
 * identity) and never decomposes a combined matrix. Keep this attribution and the upstream licence
 * notice with the adapted code.
 *
 * @tooie Tooie's models are world-absolute (DE498 builds the model from the object position through
 * 80019750), so the RT64 extended view stays identity: BK's positive-camera gEXSetViewMatrixFloat
 * compensates BK's camera-relative models and is not copied. The factors are E443C's own:
 *   P  CB124's pure perspective (P33 = 0) after the host raster correction, as E443C consumed it;
 *   R  camera+0xA4 (CA7AC), the affine rotation CAF34/D965C wrote and E443C premultiplied;
 *   A  T(-p) * S(1/s): diagonal xyz 1/s, last row xyz -p/s, p from CA7E4 and s the effective scale
 *      E44FC selected (doubled after the 80018BC4 overflow branch).
 * E443C builds A * R * P (row vectors; 80018C50 premultiplies), so V = A * R and V * P is the
 * original product before its fixed conversion. */
#ifdef TOOIE_CAMERA_GUEST
#include "common.h"
typedef f32 TooieCameraFloat32;
#else
typedef float TooieCameraFloat32;
#endif
#include "camera_identity.h"

/* One production's block: three consecutive 64-byte Mtx arena slots after the production's two
 * original matrices. RT64 copies the floats when it parses the commands. */
#define TOOIE_CAMERA_FLOAT_BYTES 192u
#define TOOIE_CAMERA_FLOAT_VIEW 64u
#define TOOIE_CAMERA_FLOAT_COMMANDS 128u
struct TooieCameraFloat {
    TooieCameraFloat32 projection[16];  /* P, row-major m[row][col] (RSP::matrixFloat order) */
    TooieCameraFloat32 view[16];        /* V = A * R */
    TooieCameraWord commands[10];       /* LOAD P, MUL V, end */
    TooieCameraWord reserved[6];
};
/* gEXMatrixFloat (rt64_extended_gbi.h): opcode word, the F3DEX2 gSPMatrix parameter byte (RT64
 * matrixFloatV1 XORs pushMask exactly as F3DEX2 matrix does), zero, RSP address. */
#define TOOIE_CAMERA_FLOAT_OPCODE 0x64000030u
#define TOOIE_CAMERA_FLOAT_LOAD 0x07u   /* PROJECTION|LOAD|NOPUSH, as the original 0xDA380007 */
#define TOOIE_CAMERA_FLOAT_MUL 0x05u    /* PROJECTION|MUL|NOPUSH */
#define TOOIE_CAMERA_FLOAT_END 0xDF000000u

static inline TooieCameraWord cam_float_bits(TooieCameraFloat32 value) {
    union { TooieCameraFloat32 f; TooieCameraWord u; } bits;
    bits.f = value;
    return bits.u;
}

/* Fills `b` for one production and returns 1, or returns 0 without using the block when an input
 * is not the shape the route needs: s positive finite, P33 = 0 (CB124 forces it) and R's last
 * column exactly (0,0,0,1) (D965C stores it), which makes V's last column exactly (0,0,0,1) as
 * RT64 isMatrixAffine requires. `block_rsp` is the block's RSP address. */
static inline TooieCameraWord cam_float_build(volatile struct TooieCameraFloat* destination, TooieCameraWord block_rsp,
    const TooieCameraFloat32 projection[16], const volatile TooieCameraFloat32 rotation[16],
    const TooieCameraFloat32 position[3], TooieCameraFloat32 scale) {
    TooieCameraWord index, row, column, term, scale_bits = cam_float_bits(scale);
    TooieCameraFloat32 inverse_scale, scaled_translation[16], sum;

    /* Sign bit rejects -0.0f and negatives; !scale_bits rejects +0.0f. */
    if ((scale_bits & 0x80000000u) || !scale_bits || scale_bits >= 0x7F800000u) return 0;
    if (cam_float_bits(projection[15]) & 0x7FFFFFFFu) return 0;
    if (((cam_float_bits(rotation[3]) | cam_float_bits(rotation[7]) | cam_float_bits(rotation[11])) &
            0x7FFFFFFFu) ||
        cam_float_bits(rotation[15]) != 0x3F800000u) return 0;

    for (index = 0; index < 16u; index++) {
        if ((cam_float_bits(projection[index]) & 0x7F800000u) == 0x7F800000u ||
            (cam_float_bits(rotation[index]) & 0x7F800000u) == 0x7F800000u) return 0;
    }
    for (index = 0; index < 3u; index++) {
        if ((cam_float_bits(position[index]) & 0x7F800000u) == 0x7F800000u) return 0;
    }
    inverse_scale = 1.0f / scale;
    if ((cam_float_bits(inverse_scale) & 0x7F800000u) == 0x7F800000u) return 0;

    for (index = 0; index < 16u; index++) scaled_translation[index] = 0.0f;
    scaled_translation[0] = scaled_translation[5] = scaled_translation[10] = inverse_scale;
    scaled_translation[15] = 1.0f;
    for (index = 0; index < 3u; index++) {
        /* Negate, then scale: (-position) * inverse_scale. */
        scaled_translation[12u + index] = -position[index] * inverse_scale;
        if ((cam_float_bits(scaled_translation[12u + index]) & 0x7F800000u) == 0x7F800000u) return 0;
    }
    for (index = 0; index < 16u; index++) destination->projection[index] = projection[index];

    /* view = scaled_translation * rotation; terms summed in order 0..3 from +0.0f.
       A refusal here leaves earlier projection/view writes in place. */
    for (row = 0; row < 4u; row++) {
        for (column = 0; column < 4u; column++) {
            sum = 0.0f;
            for (term = 0; term < 4u; term++)
                sum += scaled_translation[row * 4u + term] * rotation[term * 4u + column];
            if ((cam_float_bits(sum) & 0x7F800000u) == 0x7F800000u) return 0;
            destination->view[row * 4u + column] = sum;
        }
    }

    destination->commands[0] = TOOIE_CAMERA_FLOAT_OPCODE;
    destination->commands[1] = TOOIE_CAMERA_FLOAT_LOAD;
    destination->commands[2] = 0u;
    destination->commands[3] = block_rsp;
    destination->commands[4] = TOOIE_CAMERA_FLOAT_OPCODE;
    destination->commands[5] = TOOIE_CAMERA_FLOAT_MUL;
    destination->commands[6] = 0u;
    destination->commands[7] = block_rsp + TOOIE_CAMERA_FLOAT_VIEW;
    destination->commands[8] = TOOIE_CAMERA_FLOAT_END;
    destination->commands[9] = 0u;
    for (index = 0; index < 6u; index++) destination->reserved[index] = 0u;
    return 1;
}

#ifdef __cplusplus
static_assert(sizeof(struct TooieCameraFloat) == TOOIE_CAMERA_FLOAT_BYTES &&
    offsetof(struct TooieCameraFloat, view) == TOOIE_CAMERA_FLOAT_VIEW &&
    offsetof(struct TooieCameraFloat, commands) == TOOIE_CAMERA_FLOAT_COMMANDS, "camera float block");
#else
_Static_assert(sizeof(struct TooieCameraFloat) == TOOIE_CAMERA_FLOAT_BYTES &&
    __builtin_offsetof(struct TooieCameraFloat, view) == TOOIE_CAMERA_FLOAT_VIEW &&
    __builtin_offsetof(struct TooieCameraFloat, commands) == TOOIE_CAMERA_FLOAT_COMMANDS, "camera float block");
#endif

/* Render ortho (BK camera_transform_tagging.c viewport_setRenderViewportAndOrthoMatrix: guOrthoF and gEXMatrixFloat
 * instead of guOrtho and the fixed gSPMatrix, for the ortho's accuracy). E42F0's own bounds, near/far and scale (its
 * view, aspect and HUD pin rules choose them) as a float projection LOAD: two 64-byte arena slots after the
 * production's two original matrices, the fixed ortho (still built and still recorded in D_8012D554) and the identity
 * MODELVIEW. Only the projection is replaced: no view matrix is set (BK's identity view reset belongs to its
 * camera-relative models; Tooie's world-absolute models keep the extended view). Storage: an ortho production adds
 * two slots to its two original slots, within the arena's 5/2 bound (a perspective adds three, camera_identity.h). */
#define TOOIE_CAMERA_ORTHO_BYTES 128u
#define TOOIE_CAMERA_ORTHO_COMMANDS 64u
struct TooieCameraOrtho {
    TooieCameraFloat32 projection[16];  /* guOrthoF(l, r, b, t, n, f, scale), row-major m[row][col] */
    TooieCameraWord commands[8];        /* Enable, LOAD, end */
    TooieCameraWord reserved[8];
};

/* libultra guOrthoF's operations in its order (float divisions; translation row 3; every entry times `scale`) into
 * the block, then its LOAD and end. Returns 0 without a usable block for a degenerate or non-finite input. */
static inline TooieCameraWord cam_ortho_build(volatile struct TooieCameraOrtho* destination, TooieCameraWord block_rsp,
    TooieCameraFloat32 l, TooieCameraFloat32 r, TooieCameraFloat32 b, TooieCameraFloat32 t, TooieCameraFloat32 n,
    TooieCameraFloat32 f, TooieCameraFloat32 scale) {
    TooieCameraFloat32 m[16];
    TooieCameraWord index;

    if (r == l || t == b || f == n) return 0;
    for (index = 0; index < 16u; index++) m[index] = (index % 5u) ? 0.0f : 1.0f;
    m[0] = 2 / (r - l);
    m[5] = 2 / (t - b);
    m[10] = -2 / (f - n);
    m[12] = -(r + l) / (r - l);
    m[13] = -(t + b) / (t - b);
    m[14] = -(f + n) / (f - n);
    m[15] = 1;
    for (index = 0; index < 16u; index++) {
        m[index] *= scale;
        if ((cam_float_bits(m[index]) & 0x7F800000u) == 0x7F800000u) return 0;
    }
    for (index = 0; index < 16u; index++) destination->projection[index] = m[index];
    /* The list may be drawn without a camera identity group. Enable registers the extended
     * opcode; it does not reset camera or group state. */
    destination->commands[0] = 0xE0525464u;
    destination->commands[1] = 0x10000064u;
    destination->commands[2] = TOOIE_CAMERA_FLOAT_OPCODE;
    destination->commands[3] = TOOIE_CAMERA_FLOAT_LOAD;
    destination->commands[4] = 0u;
    destination->commands[5] = block_rsp;
    destination->commands[6] = TOOIE_CAMERA_FLOAT_END;
    destination->commands[7] = 0u;
    for (index = 0; index < 8u; index++) destination->reserved[index] = 0u;
    return 1;
}
#define TOOIE_CAMERA_ORTHO_UNOWNED 0u
#define TOOIE_CAMERA_ORTHO_READY 1u
#define TOOIE_CAMERA_ORTHO_NO_SPACE 2u
/* Check the entire production BEFORE either original matrix or float block is written. Both
 * real resident rows support every graphics role, including redirected lists and PRE. The
 * published buffer index distinguishes an exhausted row0 from the adjacent row1's first byte;
 * it is storage ownership, not a camera policy test. No extent is invented for unowned storage. */
static inline TooieCameraWord cam_ortho_admit(TooieCameraWord matrix, TooieCameraWord index,
    TooieCameraWord base0, TooieCameraWord base1) {
    const TooieCameraWord bytes = TOOIE_CAMERA_MAIN_MATRIX_BYTES;
    const TooieCameraWord needed = 128u + TOOIE_CAMERA_ORTHO_BYTES;
    TooieCameraWord base, offset;
    if (index < 2u) {
        base = index ? base1 : base0;
        if (matrix >= base && matrix - base <= bytes) {
            offset = matrix - base;
            return !(offset & 63u) && offset <= bytes - needed ?
                TOOIE_CAMERA_ORTHO_READY : TOOIE_CAMERA_ORTHO_NO_SPACE;
        }
    }
    /* A cursor in a resident row with conflicting/invalid frame ownership is not an unowned
     * compatibility path. In particular it must not overwrite the other submitted buffer. */
    if ((matrix >= base0 && matrix - base0 <= bytes) ||
        (matrix >= base1 && matrix - base1 <= bytes)) return TOOIE_CAMERA_ORTHO_NO_SPACE;
    return TOOIE_CAMERA_ORTHO_UNOWNED;
}
/* E42F0's projection command in the original LOAD's eight bytes: a call of the admitted block's list (`block` its
 * KSEG0 address), else the original fixed PROJECTION|LOAD|NOPUSH of `fixed`. Returns the arena bytes the production
 * takes beyond its two original slots. */
static inline TooieCameraWord cam_ortho_command(volatile TooieCameraWord* command, TooieCameraWord fixed,
    TooieCameraWord block) {
    if (block) {
        command[0] = 0xDE000000u;
        command[1] = block + TOOIE_CAMERA_ORTHO_COMMANDS + 0x80000000u;
        return TOOIE_CAMERA_ORTHO_BYTES;
    }
    command[0] = 0xDA380007u;
    command[1] = fixed + 0x80000000u;
    return 0u;
}
#ifdef __cplusplus
static_assert(sizeof(struct TooieCameraOrtho) == TOOIE_CAMERA_ORTHO_BYTES &&
    offsetof(struct TooieCameraOrtho, commands) == TOOIE_CAMERA_ORTHO_COMMANDS &&
    TOOIE_CAMERA_ORTHO_BYTES <= TOOIE_CAMERA_FLOAT_BYTES, "camera ortho block within the 5/2 bound");
#else
_Static_assert(sizeof(struct TooieCameraOrtho) == TOOIE_CAMERA_ORTHO_BYTES &&
    __builtin_offsetof(struct TooieCameraOrtho, commands) == TOOIE_CAMERA_ORTHO_COMMANDS &&
    TOOIE_CAMERA_ORTHO_BYTES <= TOOIE_CAMERA_FLOAT_BYTES, "camera ortho block within the 5/2 bound");
#endif
#endif
