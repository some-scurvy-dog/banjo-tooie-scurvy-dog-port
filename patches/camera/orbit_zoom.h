#ifndef TOOIE_ORBIT_ZOOM_H
#define TOOIE_ORBIT_ZOOM_H

/* A3BA8 expands the player's signed row values using two independent
 * multipliers. The third coordinate is height, not a projection angle. */
typedef struct OrbitRows {
    unsigned char mode, profile, selected, field3, locked, special, field6, field7;
    int values[3][3];
    float horizontal, vertical;
    short pitch_range;
    unsigned char unused36[3], restrict_third, unused3a, blocked;
} OrbitRows;

static inline int orbit_last_row(const OrbitRows* rows) {
    return rows->values[2][0] && !rows->restrict_third ? 3 : 2;
}

static inline int orbit_zoom_allowed(const OrbitRows* rows) {
    return !rows->locked && rows->selected >= 1 && rows->selected <= orbit_last_row(rows);
}

/* At integral positions the original row must be reproduced exactly.
 * The first two columns form an ordered pair of horizontal limits, not
 * independent coordinates. Keep the inner limit inside the outer one. */
static inline void orbit_target(const OrbitRows* rows, float position, float out[3]) {
    const float t = position - 1.0f;
    float value[3];
    for (int axis = 0; axis < 3; ++axis) {
        float a = (float)rows->values[0][axis];
        float b = (float)rows->values[1][axis];
        value[axis] = a + (b - a) * t;
        if (orbit_last_row(rows) == 3) {
            float c = (float)rows->values[2][axis];
            value[axis] += 0.5f * t * (t - 1.0f) * (c - 2.0f * b + a);
        }
    }
    // The inner bound can curve back out past the outer bound below
    // row one. Keep the outer curve continuous instead of snapping back
    // to the first preset when the two cross.
    if (value[1] < 0.0f) value[1] = 0.0f;
    if (value[0] < 0.0f) value[0] = 0.0f;
    if (value[0] > value[1]) value[0] = value[1];
    for (int axis = 0; axis < 3; ++axis)
        out[axis] = value[axis] * (axis == 2 ? rows->vertical : rows->horizontal);
}

static inline float orbit_advance(const OrbitRows* rows, float position, float up, float dt, int sensitivity) {
    int last = orbit_last_row(rows);
    int ascending = rows->values[last - 1][0] > rows->values[0][0];
    float next = position + (ascending ? -up : up) * 1.5f * (float)sensitivity * dt;
    float nearest = ascending ? 0.5f : 1.0f;
    if (next < nearest) return nearest;
    if (next > (float)last) return (float)last;
    return next;
}

static inline int orbit_same_target(const float a[3], const float b[3]) {
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

#endif
