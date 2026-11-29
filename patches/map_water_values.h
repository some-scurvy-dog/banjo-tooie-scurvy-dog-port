#ifndef TOOIE_MAP_WATER_VALUES_H
#define TOOIE_MAP_WATER_VALUES_H

/* The two wave modes share a displacement. One starts at the effect's fixed
 * height and one at the integer vertex as it exists at this callback. */
static inline float tooie_water_wave_y(unsigned mode, short fixed, short vertex, float wave) {
    return (float)(mode == 1u ? fixed : vertex) + wave;
}

/* A zero entry is an integer vertex. Check the signed halfword's truncation
 * interval before converting a candidate, including its negative endpoint. */
static inline float tooie_water_draw_y(float y, short packed) {
    if (y != 0.0f && y > -32769.0f && y < 32768.0f && (int)y == packed) return y;
    return (float)packed;
}

#endif
