#include "adapters.h"

#ifdef BASELINE_BOOT_PATCH
#include "librecomp/game.hpp"
#include "librecomp/overlays.hpp"
#include "baseline_boot_patch_bin.h"

namespace baseline_boot_patch_registry {
#include BASELINE_BOOT_PATCH_REGISTRY
}

namespace baseline {
void register_boot_patch(SectionTableEntry*, size_t) {
    recomp::overlays::register_patches(
        baseline_boot_patch_bin, baseline_boot_patch_bin_size,
        baseline_boot_patch_registry::section_table, ARRLEN(baseline_boot_patch_registry::section_table));
}
}
#endif

#ifdef BASELINE_IMPORT_recomp_syscall_handler
namespace baseline {
void register_overlay_metadata(std::span<SectionTableEntry> sections, std::span<const int> ids, size_t) {
    // The dispatcher uses these tables to resolve Tooie's movable overlays at their live guest addresses.
    publish_overlay_metadata(sections, ids);
}
}
#endif
