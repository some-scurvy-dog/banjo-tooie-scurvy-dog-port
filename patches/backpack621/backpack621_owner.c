/* Immutable original621, warm one-copy/no-remapped-DL source class.
 * The original graph/pose builders run once; this owner adds public labels. */
#define F3DEX_GBI_2
#include "../silo/silo_bridge.h"
#include "../camera/camera_projection_internal_04.h"
#include "backpack621_owner.h"
#include "rt64_extended_gbi.h"
#if !defined(TOOIE_BK_PIPELINE) || (TOOIE_BK_PIPELINE != 0 && TOOIE_BK_PIPELINE != 1)
#error Explicit boolean TOOIE_BK_PIPELINE selection required
#endif
#if !TOOIE_BK_PIPELINE
#error "TOOIE_BK_PIPELINE=0 is retired (C1-19)"
#endif
