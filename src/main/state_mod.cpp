// Private QA path for one trusted, independently built state callback.
#include "state_mod.hpp"
#include "librecomp/mods.hpp"
#include "librecomp/overlays.hpp"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace baseline::state_mod {
namespace {
// register_embedded_mod borrows the bytes. Keep them through the player session.
std::vector<uint8_t> package;

void report(uint8_t*, recomp_context* ctx) {
    const uint32_t label = uint32_t(ctx->r7);
    std::fprintf(stderr, "state-mod tag=%u api=%u ordinal=%u previous=%d current=%d\n",
        label & 0xffffu, label >> 16, uint32_t(ctx->r4), int32_t(ctx->r5), int32_t(ctx->r6));
}
}

std::string prepare(const std::filesystem::path& path) {
    if (path.empty()) return {};
    if (requested || path.filename() != "bt_state_sample.nrm")
        throw std::runtime_error("--state-mod expects one trusted bt_state_sample.nrm");
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const std::streamoff size = file.tellg();
    if (!file || size <= 0 || size > 1024 * 1024)
        throw std::runtime_error("Cannot read the state sample or it exceeds 1 MiB.");
    package.resize(static_cast<size_t>(size));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(package.data()), size))
        throw std::runtime_error("Incomplete state sample.");
    recomp::mods::register_embedded_mod(id, package);
    recomp::overlays::register_base_export("bt_report_state", report);
    requested = true;
    return id;
}
}
