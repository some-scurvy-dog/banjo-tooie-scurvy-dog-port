#define TOOIE_CAMERA_GUEST 1
#include "camera_identity.h"
#define STATE_SECTION __attribute__((section(".tooie_camera_state"),aligned(4),used))
/* Zero-initialized pools are ordinary .bss: RDRAM starts zero-filled and the game starts once per process. */
#define POOL_SECTION __attribute__((aligned(16),used))
struct TooieCameraState tooie_camera_state STATE_SECTION = {
 .control = {.magic=TOOIE_CAMERA_MAGIC,.layout=TOOIE_CAMERA_LAYOUT,
             .next_id=TOOIE_CAMERA_ID_FIRST,.next_birth=1,.next_session=1,.next_serial=1}
};
unsigned char tooie_camera_main[2][TOOIE_CAMERA_M_BYTES] POOL_SECTION;
unsigned char tooie_camera_redirected[2][TOOIE_CAMERA_R_BYTES] POOL_SECTION;
unsigned char tooie_camera_matrix[2][TOOIE_CAMERA_MAIN_MATRIX_BYTES] POOL_SECTION;
TooieCameraWord tooie_camera_matrix_heap[2] POOL_SECTION;
/* The compiler/linker place these private arrays. Keep real alignment and guest-memory limits,
 * derived from their declarations instead of a duplicated decimal total or private state size.
 * The final linked-image range check also accounts for every other guest allocation. */
_Static_assert(TOOIE_CAMERA_POOL_ALIGN >= 8u &&
    TOOIE_CAMERA_M_BYTES % TOOIE_CAMERA_POOL_ALIGN == 0u &&
    TOOIE_CAMERA_R_BYTES % TOOIE_CAMERA_POOL_ALIGN == 0u &&
    TOOIE_CAMERA_MAIN_MATRIX_BYTES % TOOIE_CAMERA_POOL_ALIGN == 0u,
    "command and matrix pool alignment");
_Static_assert(sizeof(tooie_camera_main) + sizeof(tooie_camera_redirected) +
    sizeof(tooie_camera_matrix) + sizeof(tooie_camera_matrix_heap) <= 0x01000000u,
    "resident pools fit the guest memory window");

#if defined(TOOIE_BK_PIPELINE) && TOOIE_BK_PIPELINE
extern volatile u32 D_8012D508;
/* Mirrors native camera_main: construction active, not latched, no redirect marker (D_8012D508). */
__attribute__((noinline,section(".tooie_camera_eligibility")))
int tooie_camera_main_admitted(void) {
    const volatile struct TooieCameraControl* control=&tooie_camera_state.control;
    return control->active!=0u && control->latch==0u &&
        D_8012D508==0u;
}
#endif
