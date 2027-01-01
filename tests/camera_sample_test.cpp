#include "camera_sample.h"
#include <cstdio>

// No live guest pointers or inferred camera policy. The sample must distinguish
// a selected callback from an update that is allowed to reach it.
int main() {
    if (tooie_camera_row_exists(-1) || !tooie_camera_row_exists(0) ||
        !tooie_camera_row_exists(26) || tooie_camera_row_exists(27) ||
        tooie_camera_row_exists(0x7fffffff)) {
        std::puts("Camera sample accepted an invalid dispatch index or lost an endpoint");
        return 1;
    }
    if (tooie_camera_update_flags(1, 0, 0, 1, 1) !=
            (TOOIE_CAMERA_ENABLED | TOOIE_CAMERA_CALLBACK | TOOIE_CAMERA_STRING) ||
        tooie_camera_update_flags(0, 0, 0, 1, 1) !=
            (TOOIE_CAMERA_CALLBACK | TOOIE_CAMERA_STRING) ||
        tooie_camera_update_flags(2, 1, 3, 1, 0) !=
            (TOOIE_CAMERA_ENABLED | TOOIE_CAMERA_FIRST | TOOIE_CAMERA_SKIP | TOOIE_CAMERA_CALLBACK) ||
        tooie_camera_update_flags(1, 0, 0, 0, 1) != TOOIE_CAMERA_ENABLED) {
        std::puts("Camera sample conflated callback identity, availability and update flags");
        return 1;
    }
    return 0;
}
