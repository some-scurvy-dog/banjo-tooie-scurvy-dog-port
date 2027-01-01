#ifndef TOOIE_CAMERA_SAMPLE_H
#define TOOIE_CAMERA_SAMPLE_H

/* Scalar state at the controlled player's Details update. The stored vectors
 * precede any later first-person or wrapper adjustments. No addresses cross
 * the guest boundary. */
typedef struct TooieCameraSample {
    unsigned int flags;
    int mode;
    unsigned int zoom;
    int gate;
    float eye[3], angles[3]; /* +74 position, +80 look angles (pitch/yaw/roll) */
    float desired_yaw, yaw_operand;
    float distance_low, distance_high;
    unsigned int stick_available;
    float stick_x, stick_y;
} TooieCameraSample;

#define TOOIE_CAMERA_WRAPPER   0x001u
#define TOOIE_CAMERA_MODE2     0x002u
#define TOOIE_CAMERA_LINKED    0x004u
#define TOOIE_CAMERA_ENABLED   0x008u
#define TOOIE_CAMERA_FIRST     0x010u
#define TOOIE_CAMERA_SKIP      0x020u
#define TOOIE_CAMERA_ROW       0x040u
#define TOOIE_CAMERA_CALLBACK  0x080u
#define TOOIE_CAMERA_STRING    0x100u
#define TOOIE_CAMERA_ZOOM      0x200u
#define TOOIE_CAMERA_YAW       0x400u
#define TOOIE_CAMERA_DISTANCE  0x800u
#define TOOIE_CAMERA_FORCED_ZOOM 0x1000u
#define TOOIE_CAMERA_TWO_ROWS    0x2000u
#define TOOIE_CAMERA_PIVOT       0x4000u

/* D_801247A0 ends at D_80124950. Always check before indexing. */
static inline int tooie_camera_row_exists(int mode) {
    return (unsigned int)mode < 0x1B0u / 16u;
}

/* func_80110588 checks enabled and skip before calling the mode update.
 * First-person handling is a separate adjustment after that call. */
static inline unsigned int tooie_camera_update_flags(int enabled, int first, int skip,
                                                      int has_callback, int string_callback) {
    return (enabled ? TOOIE_CAMERA_ENABLED : 0u) |
           (first ? TOOIE_CAMERA_FIRST : 0u) |
           (skip ? TOOIE_CAMERA_SKIP : 0u) |
           (has_callback ? TOOIE_CAMERA_CALLBACK : 0u) |
           (has_callback && string_callback ? TOOIE_CAMERA_STRING : 0u);
}

int tooie_camera_stick(float* x, float* y);

#ifdef __cplusplus
static_assert(sizeof(TooieCameraSample) == 68, "Camera sample is seventeen guest words");
#else
_Static_assert(sizeof(TooieCameraSample) == 68, "Camera sample is seventeen guest words");
void tooie_camera_sample(void* player, TooieCameraSample* out);
#endif
#endif
