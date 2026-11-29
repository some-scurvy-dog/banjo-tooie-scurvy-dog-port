#include "rt64_matrix_trace.hpp"
#include "rt64_edge_trace_policy.hpp"
#include "rt64_player_rows.hpp"
#include "rt64_transition_source.hpp"
#include "rt64_trace_window.hpp"

#include "hle/rt64_workload_queue.h"
#include "common/rt64_math.h"
#include "../../patches/silo/render_bridge.h"   // L05 evidence: bridge block domain
#include "../../patches/silo/bk_pipeline.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>   // L05 F4 run: steady time of the run's lines
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string_view>
#include <vector>

namespace RT64 {
namespace {

std::atomic<uint32_t> screenXTraceArm{0};
std::filesystem::path screenXTraceDirectory;
std::ofstream screenXTraceFile;
std::ofstream cameraTraceFile;
std::ofstream edgeTraceFile;
size_t screenXTraceBytes = 0;
size_t cameraTraceBytes = 0;
size_t edgeTraceBytes = 0;
constexpr size_t screenXTraceByteCap = 4U << 20;

// Dense camera history is independent of drawable visibility. It distinguishes
// guest collision oscillation from an incorrect previous projection or a
// presentation-weight reset; averaged screen coordinates cannot do that.
void traceCamera(const WorkloadQueue &queue, const GameFrame &frame, uint32_t call, float weight,
                 bool processed, uint32_t generation) {
    if (!cameraTraceFile.is_open() || !cameraTraceFile)
        return;
    // Log scene references, including shared transforms, so a secondary view
    // cannot be mistaken for the main camera. The byte cap bounds all scenes.
    for (unsigned kind = 0; kind < 2; ++kind) {
        const auto &scenes = kind == 0 ? frame.perspectiveScenes : frame.orthographicScenes;
        for (size_t sceneIndex = 0; sceneIndex < scenes.size(); ++sceneIndex) {
            for (const auto &indices : scenes[sceneIndex].projections) {
                if (!cameraTraceFile.is_open() || !cameraTraceFile)
                    return;
                const uint32_t w = indices.workloadIndex;
                if (w >= queue.workloads.size())
                    continue;
                const auto &workload = queue.workloads[w];
                const auto &data = workload.drawData;
                if (indices.fbPairIndex >= workload.fbPairs.size())
                    continue;
                const auto &pair = workload.fbPairs[indices.fbPairIndex];
                if (indices.projectionIndex >= pair.projections.size())
                    continue;
                const uint32_t p = pair.projections[indices.projectionIndex].transformsIndex;
                if (p >= data.viewTransforms.size() || p >= data.viewProjTransforms.size())
                    continue;

                const auto *map =
                    w < frame.frameMap.workloads.size() ? &frame.frameMap.workloads[w] : nullptr;
                const auto *previous = map && map->mapped && map->prevWorkloadIndex < queue.workloads.size()
                                           ? &queue.workloads[map->prevWorkloadIndex]
                                           : nullptr;
                const auto *projectionMap = map && map->mapped && p < map->viewProjections.size()
                                                ? &map->viewProjections[p]
                                                : nullptr;
                const bool mapped =
                    previous && projectionMap && projectionMap->mapped &&
                    projectionMap->prevTransformIndex < previous->drawData.viewProjTransforms.size();
                const auto &raw = data.viewProjTransforms[p];
                const auto &prior =
                    mapped ? previous->drawData.viewProjTransforms[projectionMap->prevTransformIndex] : raw;
                const auto &final = processed && p < data.modViewProjTransforms.size()
                                        ? data.modViewProjTransforms[p]
                                        : raw;

                char line[4096];
                int length = std::snprintf(
                    line, sizeof(line), "%u,%.9g,%llu,%llu,%u,%u,%u,%u,%u,%zu,%u,%u,%u", call, weight,
                    static_cast<unsigned long long>(workload.workloadId),
                    static_cast<unsigned long long>(previous ? previous->workloadId : 0), p,
                    unsigned(mapped), mapped ? projectionMap->prevTransformIndex : UINT32_MAX,
                    unsigned(processed), kind, sceneIndex, indices.fbPairIndex, indices.projectionIndex, generation);
                // view, raw, prior, final: 16 elements each, row-major.
                for (const auto *matrix : {&data.viewTransforms[p], &raw, &prior, &final}) {
                    for (int row = 0; row < 4; ++row) {
                        for (int col = 0; col < 4; ++col) {
                            if (length < 0 || size_t(length) >= sizeof(line)) {
                                cameraTraceFile.close();
                                return;
                            }
                            const int written = std::snprintf(line + length, sizeof(line) - length,
                                                              ",%.9g", float((*matrix)[row][col]));
                            if (written < 0) {
                                cameraTraceFile.close();
                                return;
                            }
                            length += written;
                        }
                    }
                }
                if (length < 0 || size_t(length) + 1 >= sizeof(line) ||
                    size_t(length) + 1 > screenXTraceByteCap - cameraTraceBytes) {
                    cameraTraceFile.close();
                    return;
                }
                line[length++] = '\n';
                cameraTraceFile.write(line, length);
                cameraTraceBytes += size_t(length);
            }
        }
    }
}

float maxAbsDifference(const hlslpp::float4x4 &a, const hlslpp::float4x4 &b, int firstColumn = 0) noexcept {
    float result = 0.0f;
    for (int row = 0; row < 4; ++row) {
        for (int column = firstColumn; column < 4; ++column) {
            result = std::max(result, std::fabs(a[row][column] - b[row][column]));
        }
    }
    return result;
}

struct ProjectionSample {
    uint32_t workload = 0;
    uint32_t index = 0;
    uint32_t group = 0;
    uint32_t previous = UINT32_MAX;
    float rawX = 0.0f, rawY = 0.0f, rawZ = 0.0f;
    float finalX = 0.0f, finalY = 0.0f, finalZ = 0.0f;
    bool present = false;
};

struct WorldSample {
    uint32_t workload = 0;
    uint32_t index = 0;
    uint32_t group = 0;
    uint32_t previous = UINT32_MAX;
    float rawX = 0.0f, rawY = 0.0f, rawZ = 0.0f;
    float finalX = 0.0f, finalY = 0.0f, finalZ = 0.0f;
};

struct TraceSummary {
    uint32_t projections = 0, mappedProjections = 0, projectionEndpointChecks = 0;
    uint32_t worlds = 0, mappedWorlds = 0, missingWorldFinals = 0;
    float projectionEndpointMax = 0.0f, projectionPriorEndpointMax = 0.0f;
    float projectionSourceDeltaMax = 0.0f, projectionSplitGapMax = 0.0f;
    float projectionFinalDeltaMax = 0.0f;
    float worldCurrentEndpointMax = 0.0f, worldPriorEndpointMax = 0.0f;
    float worldSourceDeltaMax = 0.0f, worldFinalDeltaMax = 0.0f;
    WorldSample worstWorldEndpoint{};
    ProjectionSample firstProjection{};
};

struct TriangleSummary {
    uint32_t checked = 0;
    uint32_t skipped = 0;
    uint32_t workload = 0;
    uint32_t triangle = 0;
    uint32_t firstVertex = 0, secondVertex = 0;
    uint32_t firstMatrix = 0, secondMatrix = 0;
    uint32_t firstGroup = 0, secondGroup = 0;
    float maxRatio = 1.0f;
    float maxGrowthAny = 0.0f;
    float rawLength = 0.0f, finalLength = 0.0f, previousSameLocalLength = 0.0f;
    bool edgeVelocityUsed = false;
    bool previousValid = false;
    bool previousLocalReliable = false;
};

float pointDistance(const hlslpp::float4 &a, const hlslpp::float4 &b) noexcept {
    const float dx = float(a.x) - float(b.x);
    const float dy = float(a.y) - float(b.y);
    const float dz = float(a.z) - float(b.z);
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

uint32_t worldGroupId(const DrawData &data, uint32_t matrixIndex) noexcept {
    if (matrixIndex >= data.worldTransformGroups.size()) return 0;
    const uint32_t groupIndex = data.worldTransformGroups[matrixIndex];
    return groupIndex < data.transformGroups.size() ? data.transformGroups[groupIndex].matrixId : 0;
}

void traceScreenX(const WorkloadQueue &queue, const GameFrame &frame,
    uint32_t call, float weight, bool projectionsProcessed,
    bool transformsProcessed, uint32_t generation) noexcept {
    if (!screenXTraceFile || !tooie::rt64_edge_trace::sample_enabled(call)) return;

    // Compare the same current vertices under all four matrix combinations.
    // This distinguishes a world-history mismatch from a camera-history
    // mismatch without assuming that an AUTO matrix identifies an object.
    for (uint32_t w : frame.workloads) {
        if (w >= queue.workloads.size()) continue;
        const Workload &workload = queue.workloads[w];
        const DrawData &data = workload.drawData;
        const auto *workloadMap = w < frame.frameMap.workloads.size()
            ? &frame.frameMap.workloads[w] : nullptr;
        const uint64_t previousWorkloadId = workloadMap && workloadMap->mapped &&
            workloadMap->prevWorkloadIndex < queue.workloads.size()
            ? queue.workloads[workloadMap->prevWorkloadIndex].workloadId : 0;
        const uint32_t matrixLimit = uint32_t(std::min<size_t>(
            data.worldTransforms.size(), 256));
        for (uint32_t m = 0; m < matrixLimit; ++m) {
            if (m >= data.worldTransformVertexIndices.size()) continue;
            const size_t first = data.worldTransformVertexIndices[m];
            const size_t count = data.worldTransformVertexCount(m);
            if (!count || first > data.vertexCount() || count > data.vertexCount() - first)
                continue;
            const auto &rawWorld = data.worldTransforms[m];
            const auto &finalWorld = transformsProcessed && m < data.lerpWorldTransforms.size()
                ? data.lerpWorldTransforms[m] : rawWorld;
            double sumX[4]{}, sumY[4]{};
            uint32_t samples = 0;
            uint32_t projection = UINT32_MAX;
            bool mixedProjection = false;
            const size_t stride = std::max<size_t>(1, count / 32);
            for (size_t v = first; v < first + count; v += stride) {
                if (v >= data.worldIndices.size() || data.worldIndices[v] != m ||
                    v >= data.viewProjIndices.size() || v * 3 + 2 >= data.posFloats.size())
                    continue;
                const uint32_t p = data.viewProjIndices[v];
                if (p >= data.viewProjTransforms.size() || p >= data.rspViewports.size())
                    continue;
                if (projection != UINT32_MAX && p != projection) {
                    mixedProjection = true;
                    continue;
                }
                const auto &rawProjection = data.viewProjTransforms[p];
                const auto &finalProjection = projectionsProcessed &&
                    p < data.modViewProjTransforms.size()
                    ? data.modViewProjTransforms[p] : rawProjection;
                const auto &viewport = data.rspViewports[p];
                const size_t offset = v * 3;
                const hlslpp::float4 rawLocal(data.posFloats[offset],
                    data.posFloats[offset + 1], data.posFloats[offset + 2], 1.0f);
                auto finalLocal = rawLocal;
                if (offset + 2 < data.velFloats.size())
                    finalLocal -= hlslpp::float4(data.velFloats[offset],
                        data.velFloats[offset + 1], data.velFloats[offset + 2], 0.0f)
                        * (1.0f - weight);
                const hlslpp::float4 points[4] = {
                    hlslpp::mul(hlslpp::mul(rawLocal, rawWorld), rawProjection),
                    hlslpp::mul(hlslpp::mul(finalLocal, finalWorld), finalProjection),
                    hlslpp::mul(hlslpp::mul(finalLocal, finalWorld), rawProjection),
                    hlslpp::mul(hlslpp::mul(rawLocal, rawWorld), finalProjection)
                };
                bool valid = true;
                for (const auto &point : points)
                    valid &= std::isfinite(float(point.w)) &&
                        std::fabs(float(point.w)) > 0.0001f;
                if (!valid) continue;
                double xs[4]{}, ys[4]{};
                for (uint32_t kind = 0; kind < 4; ++kind) {
                    xs[kind] = double(viewport.translate.x) +
                        double(viewport.scale.x) * double(points[kind].x) /
                            double(points[kind].w);
                    ys[kind] = double(viewport.translate.y) -
                        double(viewport.scale.y) * double(points[kind].y) /
                            double(points[kind].w);
                    if (!std::isfinite(xs[kind]) || !std::isfinite(ys[kind])) {
                        valid = false; break;
                    }
                }
                if (!valid) continue;
                for (uint32_t kind = 0; kind < 4; ++kind) {
                    sumX[kind] += xs[kind];
                    sumY[kind] += ys[kind];
                }
                projection = p;
                ++samples;
            }
            if (!samples) continue;
            const auto *map = workloadMap && workloadMap->mapped &&
                m < workloadMap->transforms.size()
                ? &workloadMap->transforms[m] : nullptr;
            const uint32_t physical = m < data.worldTransformPhysicalAddresses.size()
                ? data.worldTransformPhysicalAddresses[m] : 0;
            const auto *projectionMap = workloadMap && workloadMap->mapped &&
                projection < workloadMap->viewProjections.size()
                ? &workloadMap->viewProjections[projection] : nullptr;
            const uint32_t projectionGroup = projection < data.viewProjTransformGroups.size()
                ? data.viewProjTransformGroups[projection] : UINT32_MAX;
            const uint32_t projectionGroupId = projectionGroup < data.transformGroups.size()
                ? data.transformGroups[projectionGroup].matrixId : UINT32_MAX;
            char line[512];
            const int length = std::snprintf(line, sizeof(line),
                "%u,%.5f,%llu,%llu,%u,%u,%u,%08x,%08x,%08x,%zu,%u,%u,%u,%u,%u,%u,"
                "%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4g,%.4g,%.4g,%u\n",
                call, weight, static_cast<unsigned long long>(workload.workloadId),
                static_cast<unsigned long long>(previousWorkloadId), w, m, projection,
                worldGroupId(data, m), projectionGroupId, physical,
                count, samples, unsigned(mixedProjection),
                unsigned(map && map->mapped),
                map && map->mapped ? map->prevTransformIndex : UINT32_MAX,
                unsigned(projectionMap && projectionMap->mapped),
                projectionMap && projectionMap->mapped
                    ? projectionMap->prevTransformIndex : UINT32_MAX,
                sumX[0] / samples, sumY[0] / samples,
                sumX[1] / samples, sumY[1] / samples,
                sumX[2] / samples, sumY[2] / samples,
                sumX[3] / samples, sumY[3] / samples,
                float(rawWorld[3][0]), float(rawWorld[3][1]),
                float(rawWorld[3][2]), generation);
            if (length <= 0 || size_t(length) >= sizeof(line) ||
                size_t(length) > screenXTraceByteCap - screenXTraceBytes) {
                screenXTraceFile.close();
                return;
            }
            screenXTraceFile.write(line, length);
            screenXTraceBytes += size_t(length);
        }
    }
}

// F4 captures a rotating, bounded triangle sample. Centroids can stay stable
// while one edge stretches; these endpoints distinguish that from camera motion.
struct F4EdgePoint { float x = 0.0f, y = 0.0f, w = 0.0f; };
struct F4EdgeRecord {
    uint64_t workloadId = 0, previousWorkloadId = 0;
    uint32_t workloadSlot = 0, triangleTotal = 0, scanFirst = 0, scanCount = 0;
    uint32_t triangle = 0, vertex[2]{}, world[2]{}, physical[2]{}, group[2]{};
    uint32_t previous[2]{}, projection[2]{};
    F4EdgePoint raw[2], final[2];
    float rawLength = 0.0f, finalLength = 0.0f;
};

void writeF4EdgeLine(const char *line, int length) noexcept {
    if (!edgeTraceFile || length <= 0 ||
        size_t(length) > tooie::rt64_edge_trace::max_file_bytes - edgeTraceBytes) {
        edgeTraceFile.close();
        return;
    }
    edgeTraceFile.write(line, length);
    edgeTraceBytes += size_t(length);
    if (!edgeTraceFile) edgeTraceFile.close();
}

void traceF4Edges(const WorkloadQueue &queue, const GameFrame &frame,
    uint32_t call, float weight, bool projectionsProcessed,
    bool transformsProcessed, uint32_t generation) noexcept {
    using namespace tooie::rt64_edge_trace;
    if (!edgeTraceFile || !sample_enabled(call)) return;
    TopEdges<4, F4EdgeRecord> longest, changed;
    const uint32_t sample = call / sample_stride;
    for (uint32_t w : frame.workloads) {
        if (w >= queue.workloads.size()) continue;
        const auto &workload = queue.workloads[w];
        const auto &data = workload.drawData;
        const auto *map = w < frame.frameMap.workloads.size()
            ? &frame.frameMap.workloads[w] : nullptr;
        const uint64_t previousId = map && map->mapped &&
            map->prevWorkloadIndex < queue.workloads.size()
            ? queue.workloads[map->prevWorkloadIndex].workloadId : 0;
        const uint32_t total = uint32_t(std::min<size_t>(
            data.faceIndices.size() / 3, UINT32_MAX));
        const uint32_t count = scan_count(total, uint32_t(frame.workloads.size()));
        const uint32_t first = scan_first(sample, count, total);
        uint32_t skippedW = 0;
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t triangle = (first + i) % total;
            F4EdgePoint raw[3], final[3];
            uint32_t vertex[3]{}, world[3]{}, projection[3]{};
            bool valid = true;
            for (uint32_t corner = 0; corner < 3; ++corner) {
                const uint32_t v = data.faceIndices[size_t(triangle) * 3 + corner];
                if (v >= data.worldIndices.size() || v >= data.viewProjIndices.size() ||
                    size_t(v) * 3 + 2 >= data.posFloats.size()) {
                    valid = false; break;
                }
                const uint32_t m = data.worldIndices[v];
                const uint32_t p = data.viewProjIndices[v];
                if (m >= data.worldTransforms.size() ||
                    p >= data.viewProjTransforms.size() || p >= data.rspViewports.size()) {
                    valid = false; break;
                }
                vertex[corner] = v;
                world[corner] = m;
                projection[corner] = p;
                const size_t pos = size_t(v) * 3;
                const hlslpp::float4 rawLocal(data.posFloats[pos],
                    data.posFloats[pos + 1], data.posFloats[pos + 2], 1.0f);
                auto finalLocal = rawLocal;
                if (pos + 2 < data.velFloats.size())
                    finalLocal -= hlslpp::float4(data.velFloats[pos],
                        data.velFloats[pos + 1], data.velFloats[pos + 2], 0.0f)
                        * (1.0f - weight);
                const auto &rawWorld = data.worldTransforms[m];
                const auto &finalWorld = transformsProcessed && m < data.lerpWorldTransforms.size()
                    ? data.lerpWorldTransforms[m] : rawWorld;
                const auto &rawProjection = data.viewProjTransforms[p];
                const auto &finalProjection = projectionsProcessed &&
                    p < data.modViewProjTransforms.size()
                    ? data.modViewProjTransforms[p] : rawProjection;
                const hlslpp::float4 clips[2] = {
                    hlslpp::mul(hlslpp::mul(rawLocal, rawWorld), rawProjection),
                    hlslpp::mul(hlslpp::mul(finalLocal, finalWorld), finalProjection)
                };
                const auto &viewport = data.rspViewports[p];
                F4EdgePoint *points[2] = {&raw[corner], &final[corner]};
                for (uint32_t kind = 0; kind < 2; ++kind) {
                    const float clipW = float(clips[kind].w);
                    if (!std::isfinite(clipW) || clipW <= 0.0001f) {
                        valid = false; ++skippedW; break;
                    }
                    points[kind]->w = clipW;
                    points[kind]->x = float(viewport.translate.x) +
                        float(viewport.scale.x) * float(clips[kind].x) / clipW;
                    points[kind]->y = float(viewport.translate.y) -
                        float(viewport.scale.y) * float(clips[kind].y) / clipW;
                    if (!std::isfinite(points[kind]->x) ||
                        !std::isfinite(points[kind]->y)) valid = false;
                }
                if (!valid) break;
            }
            if (!valid) continue;
            for (uint32_t edge = 0; edge < 3; ++edge) {
                const uint32_t next = (edge + 1) % 3;
                const auto &vp = data.rspViewports[projection[edge]];
                const float width = 2.0f * float(vp.translate.x);
                const float height = 2.0f * float(vp.translate.y);
                const auto intersects = [&](const F4EdgePoint &a,
                    const F4EdgePoint &b) {
                    return std::max(a.x, b.x) >= -32.0f &&
                        std::min(a.x, b.x) <= width + 32.0f &&
                        std::max(a.y, b.y) >= -32.0f &&
                        std::min(a.y, b.y) <= height + 32.0f;
                };
                if (!intersects(raw[edge], raw[next]) &&
                    !intersects(final[edge], final[next])) continue;
                F4EdgeRecord record{};
                record.workloadId = workload.workloadId;
                record.previousWorkloadId = previousId;
                record.workloadSlot = w;
                record.triangleTotal = total;
                record.scanFirst = first;
                record.scanCount = count;
                record.triangle = triangle;
                for (uint32_t endpoint = 0; endpoint < 2; ++endpoint) {
                    const uint32_t corner = endpoint ? next : edge;
                    const uint32_t m = world[corner];
                    record.vertex[endpoint] = vertex[corner];
                    record.world[endpoint] = m;
                    record.projection[endpoint] = projection[corner];
                    record.physical[endpoint] =
                        m < data.worldTransformPhysicalAddresses.size()
                        ? data.worldTransformPhysicalAddresses[m] : 0;
                    record.group[endpoint] = worldGroupId(data, m);
                    record.previous[endpoint] = map && map->mapped &&
                        m < map->transforms.size() && map->transforms[m].mapped
                        ? map->transforms[m].prevTransformIndex : UINT32_MAX;
                    record.raw[endpoint] = raw[corner];
                    record.final[endpoint] = final[corner];
                }
                record.rawLength = std::hypot(raw[edge].x - raw[next].x,
                    raw[edge].y - raw[next].y);
                record.finalLength = std::hypot(final[edge].x - final[next].x,
                    final[edge].y - final[next].y);
                if (!std::isfinite(record.rawLength) ||
                    !std::isfinite(record.finalLength)) continue;
                longest.add(std::max(record.rawLength, record.finalLength), record);
                changed.add(std::fabs(record.finalLength - record.rawLength), record);
            }
        }
        char scanLine[192];
        const int scanLength = std::snprintf(scanLine, sizeof(scanLine),
            "scan,0,%u,%.5f,%u,%llu,%llu,%u,%u,%u,%u,%u\n",
            call, weight, generation,
            static_cast<unsigned long long>(workload.workloadId),
            static_cast<unsigned long long>(previousId), w, total, first, count, skippedW);
        if (scanLength <= 0 || size_t(scanLength) >= sizeof(scanLine)) {
            edgeTraceFile.close(); return;
        }
        writeF4EdgeLine(scanLine, scanLength);
        if (!edgeTraceFile) return;
    }
    const auto emit = [&](const char *kind, uint32_t rank,
        const F4EdgeRecord &record) {
        char line[1024];
        int length = std::snprintf(line, sizeof(line),
            "%s,%u,%u,%.5f,%u,%llu,%llu,%u,%u,%u,%u,0,%u,%u,%u,%u,%u,"
            "%08x,%08x,%08x,%08x,%u,%u,%u,%u",
            kind, rank, call, weight, generation,
            static_cast<unsigned long long>(record.workloadId),
            static_cast<unsigned long long>(record.previousWorkloadId),
            record.workloadSlot, record.triangleTotal, record.scanFirst,
            record.scanCount, record.triangle, record.vertex[0], record.vertex[1],
            record.world[0], record.world[1], record.physical[0],
            record.physical[1], record.group[0], record.group[1],
            record.previous[0], record.previous[1], record.projection[0],
            record.projection[1]);
        const float growth = record.finalLength - record.rawLength;
        const float values[] = {
            record.raw[0].x, record.raw[0].y, record.raw[0].w,
            record.raw[1].x, record.raw[1].y, record.raw[1].w,
            record.final[0].x, record.final[0].y, record.final[0].w,
            record.final[1].x, record.final[1].y, record.final[1].w,
            record.rawLength, record.finalLength, growth,
            record.rawLength > 0.0001f
                ? record.finalLength / record.rawLength : 0.0f
        };
        for (float value : values) {
            if (length <= 0 || size_t(length) >= sizeof(line)) break;
            const int written = std::snprintf(line + length, sizeof(line) - length,
                ",%.6g", value);
            if (written < 0) { length = -1; break; }
            length += written;
        }
        if (length <= 0 || size_t(length) + 1 >= sizeof(line)) {
            edgeTraceFile.close(); return;
        }
        line[length++] = '\n';
        writeF4EdgeLine(line, length);
    };
    for (uint32_t rank = 0; rank < longest.count && edgeTraceFile; ++rank)
        emit("length", rank + 1, longest.values[rank].value);
    for (uint32_t rank = 0; rank < changed.count && edgeTraceFile; ++rank)
        emit("change", rank + 1, changed.values[rank].value);
}

void traceTriangleEdges(const WorkloadQueue &queue, const GameFrame &frame,
    uint32_t sampleOrdinal, float weight, bool processed, TriangleSummary &summary) noexcept {
    const uint32_t workloadCount = uint32_t(std::max<size_t>(1, frame.workloads.size()));
    const uint32_t budget = 2048u / workloadCount;
    if (budget == 0) return;
    for (uint32_t w : frame.workloads) {
        if (w >= queue.workloads.size()) continue;
        const DrawData &data = queue.workloads[w].drawData;
        const GameFrameMap::WorkloadMap *workloadMap = w < frame.frameMap.workloads.size()
            ? &frame.frameMap.workloads[w] : nullptr;
        const DrawData *previousData = workloadMap && workloadMap->mapped &&
            workloadMap->prevWorkloadIndex < queue.workloads.size()
            ? &queue.workloads[workloadMap->prevWorkloadIndex].drawData : nullptr;
        const uint32_t triangleCount = uint32_t(data.faceIndices.size() / 3);
        if (triangleCount == 0) continue;
        const uint32_t count = std::min(budget, triangleCount);
        const uint32_t first = uint32_t((uint64_t(sampleOrdinal) * budget) % triangleCount);
        for (uint32_t t = 0; t < count; ++t) {
            const uint32_t triangle = (first + t) % triangleCount;
            uint32_t vertices[3]{};
            uint32_t matrices[3]{};
            hlslpp::float4 rawPoints[3];
            hlslpp::float4 finalPoints[3];
            hlslpp::float4 previousPoints[3];
            bool vertexVelocities[3]{};
            bool vertexLocalReliable[3]{};
            bool valid = true;
            bool previousValid = previousData != nullptr;
            for (uint32_t corner = 0; corner < 3; ++corner) {
                const uint32_t vertex = data.faceIndices[size_t(triangle) * 3 + corner];
                if (vertex >= data.worldIndices.size() ||
                    size_t(vertex) * 3 + 2 >= data.posFloats.size()) {
                    valid = false;
                    break;
                }
                const uint32_t matrix = data.worldIndices[vertex];
                if (matrix >= data.worldTransforms.size()) {
                    valid = false;
                    break;
                }
                vertices[corner] = vertex;
                matrices[corner] = matrix;
                const size_t p = size_t(vertex) * 3;
                const auto &rawMatrix = data.worldTransforms[matrix];
                const auto &finalMatrix = (processed && matrix < data.lerpWorldTransforms.size())
                    ? data.lerpWorldTransforms[matrix] : rawMatrix;
                rawPoints[corner] = hlslpp::mul(hlslpp::float4(
                    data.posFloats[p], data.posFloats[p + 1], data.posFloats[p + 2], 1.0f), rawMatrix);
                const bool velocityAvailable = p + 2 < data.velFloats.size();
                const float vx = velocityAvailable ? data.velFloats[p] : 0.0f;
                const float vy = velocityAvailable ? data.velFloats[p + 1] : 0.0f;
                const float vz = velocityAvailable ? data.velFloats[p + 2] : 0.0f;
                vertexVelocities[corner] = vx != 0.0f || vy != 0.0f || vz != 0.0f;
                finalPoints[corner] = hlslpp::mul(hlslpp::float4(
                    data.posFloats[p] - vx * (1.0f - weight),
                    data.posFloats[p + 1] - vy * (1.0f - weight),
                    data.posFloats[p + 2] - vz * (1.0f - weight), 1.0f), finalMatrix);
                if (!std::isfinite(float(rawPoints[corner].w)) ||
                    !std::isfinite(float(finalPoints[corner].w)) ||
                    std::fabs(float(rawPoints[corner].w) - 1.0f) > 0.0001f ||
                    std::fabs(float(finalPoints[corner].w) - 1.0f) > 0.0001f) {
                    valid = false;
                    break;
                }
                if (previousValid) {
                    if (matrix >= workloadMap->transforms.size() ||
                        !workloadMap->transforms[matrix].mapped ||
                        workloadMap->transforms[matrix].prevTransformIndex >= previousData->worldTransforms.size()) {
                        previousValid = false;
                    }
                    else {
                        const auto &previousMatrix = previousData->worldTransforms[
                            workloadMap->transforms[matrix].prevTransformIndex];
                        previousPoints[corner] = hlslpp::mul(hlslpp::float4(
                            data.posFloats[p] - vx, data.posFloats[p + 1] - vy,
                            data.posFloats[p + 2] - vz, 1.0f), previousMatrix);
                        if (!std::isfinite(float(previousPoints[corner].w)) ||
                            std::fabs(float(previousPoints[corner].w) - 1.0f) > 0.0001f)
                            previousValid = false;
                    }
                }
                vertexLocalReliable[corner] = matrix < data.worldTransformGroups.size() &&
                    data.worldTransformGroups[matrix] < data.transformGroups.size() &&
                    data.transformGroups[data.worldTransformGroups[matrix]].vertexInterpolation != G_EX_COMPONENT_SKIP;
            }
            if (!valid) {
                ++summary.skipped;
                continue;
            }
            ++summary.checked;
            for (uint32_t edge = 0; edge < 3; ++edge) {
                const uint32_t next = (edge + 1) % 3;
                const float rawLength = pointDistance(rawPoints[edge], rawPoints[next]);
                const float finalLength = pointDistance(finalPoints[edge], finalPoints[next]);
                if (!std::isfinite(rawLength) || !std::isfinite(finalLength) || rawLength < 1.0f) continue;
                const float ratio = finalLength / rawLength;
                summary.maxGrowthAny = std::max(summary.maxGrowthAny, finalLength - rawLength);
                if (ratio > summary.maxRatio) {
                    summary.maxRatio = ratio;
                    summary.workload = w;
                    summary.triangle = triangle;
                    summary.firstVertex = vertices[edge];
                    summary.secondVertex = vertices[next];
                    summary.firstMatrix = matrices[edge];
                    summary.secondMatrix = matrices[next];
                    summary.firstGroup = worldGroupId(data, matrices[edge]);
                    summary.secondGroup = worldGroupId(data, matrices[next]);
                    summary.rawLength = rawLength;
                    summary.finalLength = finalLength;
                    summary.previousValid = previousValid;
                    summary.previousLocalReliable = previousValid &&
                        vertexLocalReliable[edge] && vertexLocalReliable[next];
                    summary.previousSameLocalLength = previousValid
                        ? pointDistance(previousPoints[edge], previousPoints[next]) : 0.0f;
                    summary.edgeVelocityUsed = vertexVelocities[edge] || vertexVelocities[next];
                }
            }
        }
    }
}

void traceProjection(const WorkloadQueue &queue, const GameFrame &curFrame,
    const GameScene &scene, float curWeight, bool processed,
    TraceSummary &summary) noexcept {
    for (const auto &indices : scene.projections) {
        if (indices.workloadIndex >= queue.workloads.size()) continue;
        const Workload &workload = queue.workloads[indices.workloadIndex];
        if (indices.fbPairIndex >= workload.fbPairs.size()) continue;
        const auto &fbPair = workload.fbPairs[indices.fbPairIndex];
        if (indices.projectionIndex >= fbPair.projections.size()) continue;
        const Projection &projection = fbPair.projections[indices.projectionIndex];
        if (projection.scissorRect.isNull()) continue;
        const DrawData &data = workload.drawData;
        const uint32_t index = projection.transformsIndex;
        if (index >= data.viewProjTransforms.size()) continue;
        const auto &raw = data.viewProjTransforms[index];
        const auto &final = (processed && index < data.modViewProjTransforms.size())
            ? data.modViewProjTransforms[index] : raw;
        ++summary.projections;
        summary.projectionFinalDeltaMax = std::max(summary.projectionFinalDeltaMax,
            maxAbsDifference(final, raw));
        if (index < data.viewTransforms.size() && index < data.projTransforms.size()) {
            summary.projectionSplitGapMax = std::max(summary.projectionSplitGapMax,
                maxAbsDifference(hlslpp::mul(data.viewTransforms[index], data.projTransforms[index]), raw, 1));
        }
        const GameFrameMap::WorkloadMap *workloadMap =
            indices.workloadIndex < curFrame.frameMap.workloads.size()
            ? &curFrame.frameMap.workloads[indices.workloadIndex] : nullptr;
        const GameFrameMap::ViewProjectionMap *projectionMap = nullptr;
        const DrawData *previousData = nullptr;
        if (workloadMap && workloadMap->mapped &&
            workloadMap->prevWorkloadIndex < queue.workloads.size() &&
            index < workloadMap->viewProjections.size()) {
            const auto &candidate = workloadMap->viewProjections[index];
            const auto &prevData = queue.workloads[workloadMap->prevWorkloadIndex].drawData;
            if (candidate.mapped && candidate.prevTransformIndex < prevData.viewProjTransforms.size()) {
                projectionMap = &candidate;
                previousData = &prevData;
                ++summary.mappedProjections;
                summary.projectionSourceDeltaMax = std::max(summary.projectionSourceDeltaMax,
                    maxAbsDifference(raw, prevData.viewProjTransforms[candidate.prevTransformIndex], 1));
            }
        }
        if (processed && std::fabs(curWeight - 1.0f) < 0.00001f) {
            ++summary.projectionEndpointChecks;
            // Horizontal aspect adjustment changes column zero only.
            summary.projectionEndpointMax = std::max(summary.projectionEndpointMax,
                maxAbsDifference(final, raw, 1));
        }
        if (processed && previousData && projectionMap &&
            std::fabs(curWeight) < 0.00001f &&
            (projectionMap->rigidBody.lerpTranslation || projectionMap->rigidBody.lerpRotation)) {
            summary.projectionPriorEndpointMax = std::max(summary.projectionPriorEndpointMax,
                maxAbsDifference(final,
                    previousData->viewProjTransforms[projectionMap->prevTransformIndex], 1));
        }
        if (!summary.firstProjection.present) {
            auto &sample = summary.firstProjection;
            sample.present = true;
            sample.workload = indices.workloadIndex;
            sample.index = index;
            if (index < data.viewProjTransformGroups.size()) {
                const uint32_t groupIndex = data.viewProjTransformGroups[index];
                if (groupIndex < data.transformGroups.size())
                    sample.group = data.transformGroups[groupIndex].matrixId;
            }
            if (projectionMap) sample.previous = projectionMap->prevTransformIndex;
            sample.rawX = raw[3][0]; sample.rawY = raw[3][1]; sample.rawZ = raw[3][2];
            sample.finalX = final[3][0]; sample.finalY = final[3][1]; sample.finalZ = final[3][2];
        }
    }
}

void traceWorldDetails(const WorkloadQueue &queue, const GameFrame &curFrame,
    uint32_t call, bool processed) noexcept {
    uint32_t emitted = 0;
    for (uint32_t w : curFrame.workloads) {
        if (w >= queue.workloads.size()) continue;
        const DrawData &data = queue.workloads[w].drawData;
        const GameFrameMap::WorkloadMap *workloadMap = w < curFrame.frameMap.workloads.size()
            ? &curFrame.frameMap.workloads[w] : nullptr;
        const DrawData *previousData = nullptr;
        if (workloadMap && workloadMap->mapped &&
            workloadMap->prevWorkloadIndex < queue.workloads.size())
            previousData = &queue.workloads[workloadMap->prevWorkloadIndex].drawData;
        for (uint32_t index = 0; index < data.worldTransforms.size(); ++index) {
            const auto &raw = data.worldTransforms[index];
            const auto &final = (processed && index < data.lerpWorldTransforms.size())
                ? data.lerpWorldTransforms[index] : raw;
            const GameFrameMap::TransformMap *map = nullptr;
            const interop::float4x4 *previous = nullptr;
            if (previousData && index < workloadMap->transforms.size()) {
                const auto &candidate = workloadMap->transforms[index];
                if (candidate.mapped && candidate.prevTransformIndex < previousData->worldTransforms.size()) {
                    map = &candidate;
                    previous = &previousData->worldTransforms[candidate.prevTransformIndex];
                }
            }
            const uint32_t groupIndex = index < data.worldTransformGroups.size()
                ? data.worldTransformGroups[index] : UINT32_MAX;
            const TransformGroup *group = groupIndex < data.transformGroups.size()
                ? &data.transformGroups[groupIndex] : nullptr;
            const uint32_t vertices = index < data.worldTransformVertexIndices.size()
                ? data.worldTransformVertexCount(index) : 0;
            // In large attract scenes, retain early scene context and every
            // unmatched drawable part, without emitting hundreds of bones.
            if (index >= 32 && (map || vertices == 0)) continue;
            if (emitted >= 64) return;
            ++emitted;
            uint32_t nearestIndex = UINT32_MAX;
            float nearestMatrixDelta = INFINITY;
            for (uint32_t other = 0; other < data.worldTransforms.size(); ++other) {
                if (other == index) continue;
                const float delta = maxAbsDifference(raw, data.worldTransforms[other]);
                if (delta < nearestMatrixDelta) {
                    nearestMatrixDelta = delta;
                    nearestIndex = other;
                }
            }
            uint32_t priorSameIndexVertices = 0;
            float priorSameIndexVertexDelta = -1.0f;
            if (previousData && index < previousData->worldTransformVertexIndices.size() &&
                index < data.worldTransformVertexIndices.size()) {
                priorSameIndexVertices = previousData->worldTransformVertexCount(index);
                const size_t curFirst = data.worldTransformVertexIndices[index];
                const size_t prevFirst = previousData->worldTransformVertexIndices[index];
                if (vertices == priorSameIndexVertices &&
                    curFirst <= data.posFloats.size() / 3 &&
                    vertices <= data.posFloats.size() / 3 - curFirst &&
                    prevFirst <= previousData->posFloats.size() / 3 &&
                    vertices <= previousData->posFloats.size() / 3 - prevFirst) {
                    priorSameIndexVertexDelta = 0.0f;
                    for (size_t v = 0; v < size_t(vertices) * 3; ++v)
                        priorSameIndexVertexDelta = std::max(priorSameIndexVertexDelta,
                            std::fabs(data.posFloats[curFirst * 3 + v] -
                                previousData->posFloats[prevFirst * 3 + v]));
                }
            }
            std::fprintf(stderr,
                "TOOIE_MATRIX_DETAIL call=%u w=%u i=%u mapped=%u prev_w=%u prev_i=%u "
                "gid=%08x addr=%08x phys=%08x verts=%u near_i=%u near_matrix=%.6g "
                "prev_same_verts=%u prev_same_posmax=%.6g decomp=%u flags=%u%u%u%u%u "
                "raw=%.5g,%.5g,%.5g prev=%.5g,%.5g,%.5g final=%.5g,%.5g,%.5g "
                "src_delta=%.6g final_delta=%.6g prior_err=%.6g\n",
                call, w, index, unsigned(map != nullptr),
                previous ? workloadMap->prevWorkloadIndex : UINT32_MAX,
                map ? map->prevTransformIndex : UINT32_MAX,
                group ? group->matrixId : 0,
                index < data.worldTransformSegmentedAddresses.size()
                    ? data.worldTransformSegmentedAddresses[index] : 0,
                index < data.worldTransformPhysicalAddresses.size()
                    ? data.worldTransformPhysicalAddresses[index] : 0,
                vertices, nearestIndex, nearestMatrixDelta,
                priorSameIndexVertices, priorSameIndexVertexDelta,
                map ? unsigned(map->rigidBody.lerpDecompose) : 0,
                map ? unsigned(map->rigidBody.lerpTranslation) : 0,
                map ? unsigned(map->rigidBody.lerpRotation) : 0,
                map ? unsigned(map->rigidBody.lerpScale) : 0,
                map ? unsigned(map->rigidBody.lerpSkew) : 0,
                map ? unsigned(map->rigidBody.lerpPerspective) : 0,
                raw[3][0], raw[3][1], raw[3][2],
                previous ? (*previous)[3][0] : 0.0f,
                previous ? (*previous)[3][1] : 0.0f,
                previous ? (*previous)[3][2] : 0.0f,
                final[3][0], final[3][1], final[3][2],
                previous ? maxAbsDifference(raw, *previous) : 0.0f,
                maxAbsDifference(final, raw),
                previous ? maxAbsDifference(map->rigidBody.lerp(0.0f, *previous, raw, true), *previous) : 0.0f);
        }
    }
}

} // namespace

// ---- F4 player correspondence rows (rt64_player_rows.hpp) ----------------------------------
namespace {
template <class Matrix> void tooieCopyBits(const Matrix &matrix, uint32_t (&out)[16]) noexcept {
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            const float value = float(matrix[row][col]);
            std::memcpy(&out[row * 4 + col], &value, sizeof(value));
        }
    }
}

const TransformGroup *tooieWorldGroup(const DrawData &data, uint32_t index) noexcept {
    if (index >= data.worldTransformGroups.size()) return nullptr;
    const uint32_t group = data.worldTransformGroups[index];
    return group < data.transformGroups.size() ? &data.transformGroups[group] : nullptr;
}

// The group ID of viewProj index p, when its group is inside the draw data.
bool tooieProjectionGroup(const DrawData &data, uint32_t p, uint32_t &id) noexcept {
    if (p >= data.viewProjTransformGroups.size() || data.viewProjTransformGroups[p] >= data.transformGroups.size())
        return false;
    id = data.transformGroups[data.viewProjTransformGroups[p]].matrixId;
    return true;
}

// RT64 allocation-range count (may include modified copies owned by an earlier transform).
// Zero also covers an unavailable/invalid range; not an exact drawn-vertex count.
uint32_t tooieWorldVertices(const DrawData &data, uint32_t index, uint32_t &first) noexcept {
    first = 0;
    if (index >= data.worldTransformVertexIndices.size()) return 0;
    first = data.worldTransformVertexIndices[index];
    const uint32_t end = index + 1 < data.worldTransformVertexIndices.size()
        ? data.worldTransformVertexIndices[index + 1] : data.vertexCount();
    return first <= end && end <= data.vertexCount() ? end - first : 0;
}

// Max model-space position change between two equally sized vertex ranges (RT64 matchTransform velocity input).
float tooieVertexDelta(const DrawData &current, uint32_t first, const DrawData &previous, uint32_t priorFirst,
    uint32_t count) noexcept {
    if (size_t(first) + count > current.posFloats.size() / 3 || size_t(priorFirst) + count > previous.posFloats.size() / 3)
        return -1.0f;
    float delta = 0.0f;
    for (size_t i = 0; i < size_t(count) * 3; ++i) {
        const float step = std::fabs(current.posFloats[size_t(first) * 3 + i] - previous.posFloats[size_t(priorFirst) * 3 + i]);
        if (!std::isfinite(step)) return INFINITY;
        delta = std::max(delta, step);
    }
    return std::isfinite(delta) ? delta : INFINITY;
}

uint32_t tooieLerpFlags(const RigidBody &body, bool transform) noexcept {
    return (body.lerpDecompose ? uint32_t(TooiePlayerTransform::LerpDecompose) : 0u) |
        (body.lerpTranslation ? uint32_t(TooiePlayerTransform::LerpTranslation) : 0u) |
        (body.lerpRotation ? uint32_t(TooiePlayerTransform::LerpRotation) : 0u) |
        (transform && body.lerpScale ? uint32_t(TooiePlayerTransform::LerpScale) : 0u) |
        (transform && body.lerpSkew ? uint32_t(TooiePlayerTransform::LerpSkew) : 0u);
}
} // namespace

bool tooieIsPlayerTransformId(uint32_t id) noexcept {
    return (id >= TOOIE_BK_PLAYER_ID_START && id < TOOIE_BK_PLAYER_ID_END) ||
        (id >= TOOIE_BK_PLAYER_SLOT_ID_START && id < TOOIE_BK_PLAYER_SLOT_ID_END);
}

// L05 evidence: the bridge block domain is exactly [0x90000000, 0xA0000000); camera IDs start at its end.
static_assert(TOOIE_BRIDGE_ID_BASE == 0x90000000u && TOOIE_BRIDGE_ID_BASE + TOOIE_BRIDGE_BLOCK_COUNT * 512u == 0xA0000000u,
    "bridge block domain changed: re-derive the L05 +129 predicate");
bool tooieIsBridgePlayerOuterId(uint32_t id) noexcept {
    return id >= TOOIE_BRIDGE_ID_BASE && id - TOOIE_BRIDGE_ID_BASE < TOOIE_BRIDGE_BLOCK_COUNT * 512u &&
        (id - TOOIE_BRIDGE_ID_BASE) % 512u == 129u;
}

void tooieCountBridgePlayerOuter(const DrawData &data, TooieBridgeOuterCount &count) noexcept {
    for (uint32_t index = 0; index < data.worldTransforms.size(); ++index) {
        ++count.worlds;
        if (index >= data.worldTransformGroups.size() ||
            data.worldTransformGroups[index] >= data.transformGroups.size()) { ++count.unresolved; continue; }
        const uint32_t id = data.transformGroups[data.worldTransformGroups[index]].matrixId;
        if (tooieIsPlayerTransformId(id)) ++count.players;
        if (!tooieIsBridgePlayerOuterId(id)) continue;
        if (!count.hits++) { count.firstIndex = index; count.firstId = id; }
    }
}

bool tooieIsSupplementalRootId(uint32_t id) noexcept {
    const bool actor = id >= TOOIE_BK_ACTOR_ID_START && id < TOOIE_BK_ACTOR_ID_END;
    // Menu model components occupy even 256-ID blocks, their option-box sprite components the odd ones.
    const bool menu = id >= tooieMenuModelIdStart && id < tooieMenuModelIdEnd;
    // All five transition windows are models, including odd blocks.
    const bool transition = id >= tooieTransitionIdStart && id < tooieTransitionIdEnd;
    // Shadow modelview roots occupy the gap between the two player domains.
    // Projection-only group IDs have no world transform and are collected through referenced vertices.
    const bool shadow = id >= TOOIE_BK_PLAYER_ID_END && id < TOOIE_BK_PLAYER_SLOT_ID_START;
    // Option-box text: the first glyph of each 128-ID line only; the text projection ID (the range end) is excluded.
    const bool text = id >= tooieMenuTextIdStart && id < tooieMenuTextIdEnd && !(id & 0x7Fu);
    return (!(id & 0xFFu) && (actor || menu || transition || shadow)) || text;
}

namespace {
// Orthographic witness groups: AUTO, IGNORE and every explicit ID that no player or supplemental-root row reports.
bool tooieOrthoWitnessGroup(uint32_t id) noexcept {
    return id == G_EX_ID_AUTO || !(tooieIsPlayerTransformId(id) || tooieIsSupplementalRootId(id));
}
// Option-box UI groups (menu model/sprite components, text lines). Each owns few matrices; all are observed together.
bool tooieIsMenuUiId(uint32_t id) noexcept {
    return (id >= tooieMenuModelIdStart && id < tooieMenuModelIdEnd) || (id >= tooieMenuTextIdStart && id < tooieMenuTextIdEnd);
}
} // namespace

bool tooiePlayerPriorSlotValid(const GameFrameMap::WorkloadMap *map, uint32_t currentSlot, uint64_t currentId,
    const std::vector<uint32_t> &previousWorkloads, size_t queueWorkloads, uint64_t previousId) noexcept {
    if (!map || !map->mapped || map->prevWorkloadIndex >= queueWorkloads ||
        map->prevWorkloadIndex == currentSlot || previousId == currentId) return false;
    return std::find(previousWorkloads.begin(), previousWorkloads.end(), map->prevWorkloadIndex) !=
        previousWorkloads.end();
}

void tooieCollectPlayerRows(uint64_t presentation, const DrawData &current, uint32_t currentSlot,
    uint64_t currentId, const GameFrameMap::WorkloadMap *map, const DrawData *previous,
    uint32_t previousSlot, uint64_t previousId, float weight, float previousWeight, uint32_t frameFlags,
    bool projectionsProcessed, bool transformsProcessed, std::vector<TooiePlayerTransform> &rows,
    std::vector<TooiePlayerProjection> &projections, bool supplementalRoots, bool representativesOnly) noexcept {
    using Row = TooiePlayerTransform;
    using ProjectionRow = TooiePlayerProjection;
    const uint32_t owner = (map && map->mapped ? uint32_t(Row::OwnerMapped) : 0u) |
        (previous ? uint32_t(Row::PriorSlotValid) : 0u);
    auto project = [&](uint32_t p) noexcept -> bool {
        for (const auto &existing : projections) {
            if (existing.presentation == presentation &&
                existing.workload_slot == currentSlot &&
                existing.index == p) {
                return true;
            }
        }
        if (projections.size() >= tooiePlayerProjectionsPerPresentation ||
            projections.size() >= projections.capacity()) {
            return false;
        }

        ProjectionRow q{};
        q.presentation = presentation;
        q.workload_id = currentId;
        q.workload_slot = currentSlot;
        q.previous_slot = previousSlot;
        q.previous_workload_id = previous ? previousId : 0;
        q.flags = owner | (projectionsProcessed ? uint32_t(ProjectionRow::ProjectionsProcessed) : 0u);
        q.index = p;
        q.weight = weight;

        if (p < current.viewProjTransformGroups.size() &&
            current.viewProjTransformGroups[p] < current.transformGroups.size()) {
            q.flags |= ProjectionRow::GroupKnown;
            q.group_id = current.transformGroups[current.viewProjTransformGroups[p]].matrixId;
        }
        tooieCopyBits(current.viewProjTransforms[p], q.raw);
        if (projectionsProcessed && p < current.modViewProjTransforms.size()) {
            q.flags |= ProjectionRow::Final;
            tooieCopyBits(current.modViewProjTransforms[p], q.final);
        }
        if (map && p < map->viewProjections.size() && map->viewProjections[p].mapped) {
            const auto &mapping = map->viewProjections[p];
            q.flags |= ProjectionRow::Mapped | tooieLerpFlags(mapping.rigidBody, false);
            q.previous_index = mapping.prevTransformIndex;
            if (previous && mapping.prevTransformIndex < previous->viewProjTransforms.size()) {
                q.flags |= ProjectionRow::PriorIndexValid;
                tooieCopyBits(previous->viewProjTransforms[mapping.prevTransformIndex], q.prior);
                tooieProjectionGroup(*previous, mapping.prevTransformIndex, q.previous_group_id);
            }
        }
        projections.push_back(q);
        return true;
    };
    size_t supplementalCount = supplementalRoots ? std::count_if(rows.begin(), rows.end(),
        [](const Row& row) { return tooieIsSupplementalRootId(row.group_id); }) : 0u;
    const size_t count = std::min(current.worldTransforms.size(), current.worldTransformGroups.size());
    const bool menuFirst = supplementalRoots && representativesOnly;
    for (unsigned priority = 0; priority < (menuFirst ? 2u : 1u); ++priority) {
        for (uint32_t t = 0; t < count; ++t) {
            const TransformGroup *group = tooieWorldGroup(current, t);
            if (!group ||
                !(supplementalRoots
                    ? tooieIsSupplementalRootId(group->matrixId)
                    : tooieIsPlayerTransformId(group->matrixId))) {
                continue;
            }
            if (menuFirst && tooieIsMenuUiId(group->matrixId) != (priority == 0u)) {
                continue;
            }

            if (supplementalRoots) {
                // A group may own many matrices. Give late groups a representative before duplicates
                // consume the shared budget; a later fill pass retains remaining matrices when possible.
                // A menu UI group keeps every matrix in the representative pass (a box root group owns two).
                const bool every = tooieIsMenuUiId(group->matrixId);
                const bool retained = std::any_of(rows.begin(), rows.end(), [&](const Row& row) {
                    return row.workload_id == currentId &&
                        row.workload_slot == currentSlot &&
                        (representativesOnly && !every ? row.group_id == group->matrixId : row.index == t);
                });
                if (retained) {
                    continue;
                }
            }

            if (supplementalRoots && supplementalCount >= tooieOwnedRootsPerPresentation) {
                if (!rows.empty()) {
                    rows.back().flags |= Row::Truncated;
                }
                return;
            }
            if (rows.size() >= tooiePlayerRowsPerPresentation || rows.size() >= rows.capacity()) {
                if (!rows.empty()) {
                    rows.back().flags |= Row::Truncated;
                }
                return;
            }

            Row row{};
            row.presentation = presentation;
            row.workload_id = currentId;
            row.workload_slot = currentSlot;
            row.previous_slot = previousSlot;
            row.previous_workload_id = previous ? previousId : 0;
            row.weight = weight;
            row.previous_weight = previousWeight;
            row.flags = frameFlags | owner | (transformsProcessed ? uint32_t(Row::TransformsProcessed) : 0u);
            row.index = t;
            row.group_id = group->matrixId;

            // Only the group's first retained matrix is its representative; a menu group's later matrices are plain rows.
            if (supplementalRoots && representativesOnly &&
                !std::any_of(rows.begin(), rows.end(), [&](const Row& r) {
                    return r.workload_id == currentId &&
                        r.workload_slot == currentSlot &&
                        r.group_id == group->matrixId;
                })) {
                row.flags |= Row::Representative;
                for (uint32_t i = 0; i < count; ++i) {
                    const TransformGroup *other = tooieWorldGroup(current, i);
                    if (other && other->matrixId == group->matrixId) {
                        ++row.group_matrix_count;
                    }
                }
            }

            uint32_t first = 0;
            row.vertices = tooieWorldVertices(current, t, first);
            row.physical = t < current.worldTransformPhysicalAddresses.size()
                ? current.worldTransformPhysicalAddresses[t]
                : 0;
            if (supplementalRoots && group->vertexInterpolation == G_EX_COMPONENT_SKIP) {
                row.flags |= Row::VertexSkip;
            }
            tooieCopyBits(current.worldTransforms[t], row.raw);
            if (transformsProcessed && t < current.lerpWorldTransforms.size()) {
                row.flags |= Row::Interpolated;
                tooieCopyBits(current.lerpWorldTransforms[t], row.interpolated);
            }

            for (uint32_t v = first; v < first + row.vertices; ++v) {
                if (v >= current.viewProjIndices.size() ||
                    current.worldIndices[v] != t ||
                    current.viewProjIndices[v] >= current.viewProjTransforms.size()) {
                    row.flags |= Row::ProjectionIncomplete;
                    continue;
                }
                const uint32_t p = current.viewProjIndices[v];
                if (!(row.flags & Row::ProjectionKnown)) {
                    row.projection = p;
                    row.flags |= Row::ProjectionKnown;
                } else if (p != row.projection) {
                    row.flags |= Row::ProjectionMixed;
                }
                if (!project(p)) {
                    row.flags |= Row::ProjectionTruncated;
                }
            }

            if (map && t < map->transforms.size() && map->transforms[t].mapped) {
                const auto &mapping = map->transforms[t];
                row.flags |= Row::Mapped | tooieLerpFlags(mapping.rigidBody, true);
                row.previous_index = mapping.prevTransformIndex;
                const TransformGroup *prior = previous && mapping.prevTransformIndex < previous->worldTransforms.size()
                    ? tooieWorldGroup(*previous, mapping.prevTransformIndex)
                    : nullptr;
                if (prior) {
                    uint32_t priorFirst = 0;
                    row.flags |= Row::PriorIndexValid;
                    row.previous_group_id = prior->matrixId;
                    row.previous_vertices = tooieWorldVertices(*previous, mapping.prevTransformIndex, priorFirst);
                    tooieCopyBits(previous->worldTransforms[mapping.prevTransformIndex], row.prior);
                    // Owned geometry under a matched root: vertex motion only over an unchanged range; a count change is
                    // range topology (vertices != previous_vertices) and keeps -1.
                    if (supplementalRoots && row.vertices && row.previous_vertices == row.vertices) {
                        row.vertex_delta = tooieVertexDelta(current, first, *previous, priorFirst, row.vertices);
                        if (row.vertex_delta >= 0.0f) {
                            row.flags |= Row::VertexMeasured;
                        }
                    }
                }
            }

            rows.push_back(row);
            if (supplementalRoots) {
                ++supplementalCount;
            }
        }
    }
}

// ---- Warp-UI witness (rt64_player_rows.hpp) --------------------------------------------------
bool tooiePairScenes(const float *difference, uint32_t currentScenes, uint32_t previousScenes,
    uint32_t *paired) noexcept {
    if (currentScenes > tooieOrthoPairingScenes || previousScenes > tooieOrthoPairingScenes) return false;
    for (uint32_t k = 0; k < currentScenes * previousScenes; ++k)
        if (std::isnan(difference[k])) return false;
    bool currentUsed[tooieOrthoPairingScenes]{}, previousUsed[tooieOrthoPairingScenes]{};
    for (uint32_t i = 0; i < currentScenes; ++i) paired[i] = UINT32_MAX;
    // Taking the smallest remaining candidate whose sides are both free, ties in (current, previous)
    // order, is exactly RT64's stable_sort followed by the skip-if-either-side-matched walk.
    for (;;) {
        uint32_t bestCurrent = UINT32_MAX, bestPrevious = UINT32_MAX;
        float best = 0.0f;
        for (uint32_t i = 0; i < currentScenes; ++i) {
            if (currentUsed[i]) continue;
            for (uint32_t j = 0; j < previousScenes; ++j) {
                if (previousUsed[j]) continue;
                const float d = difference[i * previousScenes + j];
                if (bestCurrent == UINT32_MAX || d < best) { best = d; bestCurrent = i; bestPrevious = j; }
            }
        }
        if (bestCurrent == UINT32_MAX) return true;
        currentUsed[bestCurrent] = previousUsed[bestPrevious] = true;
        paired[bestCurrent] = bestPrevious;
    }
}

bool tooieOrthoSceneInterpolating(const DrawData &current, const GameFrameMap::WorkloadMap *map,
    const DrawData *previous, uint32_t transformsIndex) noexcept {
    if (!map || !map->mapped || !previous || transformsIndex >= map->viewProjections.size() ||
        transformsIndex >= current.viewProjTransforms.size()) return false;
    const auto &mapping = map->viewProjections[transformsIndex];
    if (!mapping.mapped || mapping.prevTransformIndex >= previous->viewProjTransforms.size()) return false;
    uint32_t raw[16], prior[16];
    tooieCopyBits(current.viewProjTransforms[transformsIndex], raw);
    tooieCopyBits(previous->viewProjTransforms[mapping.prevTransformIndex], prior);
    return std::memcmp(raw, prior, sizeof(raw)) != 0;
}

bool tooieCollectOrthoScene(uint64_t presentation, const DrawData &current, uint32_t currentSlot,
    uint64_t currentId, const GameFrameMap::WorkloadMap *map, const DrawData *previous, uint32_t previousSlot,
    uint64_t previousId, float weight, bool projectionsProcessed, uint32_t transformsIndex,
    const TooieOrthoScene &scene, std::vector<TooiePlayerProjection> &projections) noexcept {
    using ProjectionRow = TooiePlayerProjection;
    const uint32_t p = transformsIndex;
    if (p >= current.viewProjTransforms.size()) return true;
    if (projections.size() >= projections.capacity()) return false;
    ProjectionRow q{};
    q.presentation = presentation; q.workload_id = currentId; q.workload_slot = currentSlot;
    q.previous_slot = previousSlot; q.previous_workload_id = previous ? previousId : 0;
    q.flags = (map && map->mapped ? uint32_t(ProjectionRow::OwnerMapped) : 0u) |
        (previous ? uint32_t(ProjectionRow::PriorSlotValid) : 0u) |
        (projectionsProcessed ? uint32_t(ProjectionRow::ProjectionsProcessed) : 0u) |
        uint32_t(ProjectionRow::OrthoScene) | (scene.flags & uint32_t(ProjectionRow::SceneCensus |
            ProjectionRow::SceneCrossWorkload | ProjectionRow::PairKnown));
    q.index = p; q.weight = weight;
    if (tooieProjectionGroup(current, p, q.group_id)) q.flags |= ProjectionRow::GroupKnown;
    tooieCopyBits(current.viewProjTransforms[p], q.raw);
    if (projectionsProcessed && p < current.modViewProjTransforms.size()) {
        q.flags |= ProjectionRow::Final;
        tooieCopyBits(current.modViewProjTransforms[p], q.final);
    }
    if (map && p < map->viewProjections.size() && map->viewProjections[p].mapped) {
        const auto &mapping = map->viewProjections[p];
        q.flags |= ProjectionRow::Mapped | tooieLerpFlags(mapping.rigidBody, false);
        q.previous_index = mapping.prevTransformIndex;
        if (previous && mapping.prevTransformIndex < previous->viewProjTransforms.size()) {
            q.flags |= ProjectionRow::PriorIndexValid;
            tooieCopyBits(previous->viewProjTransforms[mapping.prevTransformIndex], q.prior);
            tooieProjectionGroup(*previous, mapping.prevTransformIndex, q.previous_group_id);
        }
    }
    q.scene = std::min(scene.ordinal, uint32_t(0xFFFFu)) | (std::min(scene.position, uint32_t(0xFFFFu)) << 16);
    q.scene_projections = scene.projections;
    q.scene_counts = std::min(scene.scenes, uint32_t(0xFFFFu)) | (std::min(scene.previousScenes, uint32_t(0xFFFFu)) << 16);
    if (q.flags & ProjectionRow::PairKnown) {
        q.paired_scene = scene.pairedScene;
        q.paired_group_id = scene.pairedGroupId;
    }
    projections.push_back(q);
    return true;
}

void tooieCollectAutoOrtho(uint64_t presentation, const DrawData &current, uint32_t currentSlot,
    uint64_t currentId, const GameFrameMap::WorkloadMap *map, const DrawData *previous, uint32_t previousSlot,
    uint64_t previousId, float weight, float previousWeight, uint32_t frameFlags, bool transformsProcessed,
    const uint32_t *ortho, size_t orthoCount, TooieAutoOrthoTop &top) noexcept {
    using Row = TooiePlayerTransform;
    const uint32_t owner = (map && map->mapped ? uint32_t(Row::OwnerMapped) : 0u) |
        (previous ? uint32_t(Row::PriorSlotValid) : 0u);
    const size_t count = std::min(current.worldTransforms.size(), current.worldTransformGroups.size());
    uint32_t eligible = 0;
    for (uint32_t t = 0; t < count; ++t) {
        const TransformGroup *group = tooieWorldGroup(current, t);
        if (!group || !tooieOrthoWitnessGroup(group->matrixId)) continue;
        uint32_t first = 0, projection = UINT32_MAX, flags = 0;
        const uint32_t vertices = tooieWorldVertices(current, t, first);
        for (uint32_t v = first; v < first + vertices; ++v) {
            if (v >= current.viewProjIndices.size() || current.worldIndices[v] != t ||
                current.viewProjIndices[v] >= current.viewProjTransforms.size()) {
                flags |= Row::ProjectionIncomplete;
                continue;
            }
            const uint32_t p = current.viewProjIndices[v];
            if (projection == UINT32_MAX) projection = p;
            else if (p != projection) flags |= Row::ProjectionMixed;
        }
        if (projection == UINT32_MAX || std::find(ortho, ortho + orthoCount, projection) == ortho + orthoCount)
            continue;
        ++eligible;
        const GameFrameMap::TransformMap *mapping = map && t < map->transforms.size() && map->transforms[t].mapped
            ? &map->transforms[t] : nullptr;
        const bool priorInside = mapping && previous && mapping->prevTransformIndex < previous->worldTransforms.size();
        float key = -1.0f, vertexDelta = -1.0f;
        if (priorInside) {
            const auto &raw = current.worldTransforms[t];
            const auto &prior = previous->worldTransforms[mapping->prevTransformIndex];
            const float dx = float(raw[3][0]) - float(prior[3][0]);
            const float dy = float(raw[3][1]) - float(prior[3][1]);
            const float dz = float(raw[3][2]) - float(prior[3][2]);
            key = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (!std::isfinite(key)) key = INFINITY;
            // A part whose geometry moves under a static matrix ranks by its vertex change.
            uint32_t priorFirst = 0;
            if (vertices && tooieWorldVertices(*previous, mapping->prevTransformIndex, priorFirst) == vertices)
                vertexDelta = tooieVertexDelta(current, first, *previous, priorFirst, vertices);
            key = std::max(key, vertexDelta);
        }
        size_t at = top.count;
        while (at > 0 && top.keys[at - 1] < key) --at;
        if (at >= top.rows.size()) continue;
        Row row{};
        row.presentation = presentation; row.workload_id = currentId; row.workload_slot = currentSlot;
        row.previous_slot = previousSlot; row.previous_workload_id = previous ? previousId : 0;
        row.weight = weight; row.previous_weight = previousWeight;
        row.flags = frameFlags | owner | flags | Row::AutoOrtho | Row::ProjectionKnown |
            (transformsProcessed ? uint32_t(Row::TransformsProcessed) : 0u) |
            (group->matrixId != G_EX_ID_AUTO ? uint32_t(Row::UnrootedOrtho) : 0u) |
            (group->vertexInterpolation == G_EX_COMPONENT_SKIP ? uint32_t(Row::VertexSkip) : 0u);
        row.index = t; row.group_id = group->matrixId; row.vertices = vertices; row.projection = projection;
        row.vertex_delta = vertexDelta;
        if (vertexDelta >= 0.0f) row.flags |= Row::VertexMeasured;
        row.physical = t < current.worldTransformPhysicalAddresses.size() ? current.worldTransformPhysicalAddresses[t] : 0;
        tooieCopyBits(current.worldTransforms[t], row.raw);
        if (transformsProcessed && t < current.lerpWorldTransforms.size()) {
            row.flags |= Row::Interpolated;
            tooieCopyBits(current.lerpWorldTransforms[t], row.interpolated);
        }
        if (mapping) {
            row.flags |= Row::Mapped | tooieLerpFlags(mapping->rigidBody, true);
            row.previous_index = mapping->prevTransformIndex;
            const TransformGroup *prior = priorInside ? tooieWorldGroup(*previous, mapping->prevTransformIndex) : nullptr;
            if (prior) {
                uint32_t priorFirst = 0;
                row.flags |= Row::PriorIndexValid;
                row.previous_group_id = prior->matrixId;
                row.previous_vertices = tooieWorldVertices(*previous, mapping->prevTransformIndex, priorFirst);
                tooieCopyBits(previous->worldTransforms[mapping->prevTransformIndex], row.prior);
            }
        }
        for (size_t i = std::min(top.count, top.rows.size() - 1); i > at; --i) {
            top.rows[i] = top.rows[i - 1];
            top.keys[i] = top.keys[i - 1];
        }
        top.rows[at] = row;
        top.keys[at] = key;
        if (top.count < top.rows.size()) ++top.count;
    }
    for (size_t i = 0; i < top.count; ++i)
        if (top.rows[i].presentation == presentation && top.rows[i].workload_slot == currentSlot &&
            top.rows[i].workload_id == currentId) top.rows[i].group_matrix_count = eligible;
    top.eligible += eligible;
}

void tooieEmitAutoOrtho(const TooieAutoOrthoTop &top, std::vector<TooiePlayerTransform> &rows) noexcept {
    size_t added = 0;
    for (size_t i = 0; i < top.count && rows.size() < rows.capacity(); ++i, ++added) rows.push_back(top.rows[i]);
    if (added && (added < top.eligible || top.truncated)) rows.back().flags |= TooiePlayerTransform::Truncated;
}

namespace {
// One scene projection's workload and viewProj index, or nullptr when any index is outside the data.
const Workload *tooieSceneProjection(const WorkloadQueue &queue, const GameIndices::Projection &indices,
    uint32_t &transformsIndex) noexcept {
    transformsIndex = UINT32_MAX;
    if (indices.workloadIndex >= queue.workloads.size()) return nullptr;
    const Workload &workload = queue.workloads[indices.workloadIndex];
    if (indices.fbPairIndex >= workload.fbPairs.size()) return nullptr;
    const auto &pair = workload.fbPairs[indices.fbPairIndex];
    if (indices.projectionIndex >= pair.projections.size()) return nullptr;
    transformsIndex = pair.projections[indices.projectionIndex].transformsIndex;
    return transformsIndex < workload.drawData.viewProjTransforms.size() ? &workload : nullptr;
}

// Warp-UI witness after every player and supplemental row. Census: the first presentation carrying this
// frame's first workload ID. Scene rows use their own cap after the player projections; AUTO rows use
// their own cap after the player rows. Workload IDs only; no bk_frame is inferred.
void traceOrthoWitness(const WorkloadQueue &queue, const GameFrame &curFrame, const GameFrame &prevFrame,
    uint64_t presentation, float curWeight, float prevWeight, uint32_t frameFlags, bool projectionsProcessed,
    bool transformsProcessed, std::vector<TooiePlayerTransform> &rows,
    std::vector<TooiePlayerProjection> &projections) noexcept {
    using ProjectionRow = TooiePlayerProjection;
    static uint64_t censusWorkload = 0;
    static std::vector<uint32_t> orthoIndices;
    static float difference[tooieOrthoPairingScenes * tooieOrthoPairingScenes];
    static uint32_t paired[tooieOrthoPairingScenes];
    static TooieAutoOrthoTop top;
    bool census = false;
    if (!curFrame.workloads.empty() && curFrame.workloads[0] < queue.workloads.size()) {
        const uint64_t id = queue.workloads[curFrame.workloads[0]].workloadId;
        census = id != censusWorkload;
        censusWorkload = id;
    }
    // The same slot, prior and map rules as the player rows (tracePlayerRows).
    struct Prior { const GameFrameMap::WorkloadMap *map; const DrawData *previous; uint32_t recorded; uint64_t previousId; };
    const auto prior = [&](uint32_t c) noexcept {
        Prior out{c < curFrame.frameMap.workloads.size() ? &curFrame.frameMap.workloads[c] : nullptr, nullptr, UINT32_MAX, 0};
        out.recorded = out.map && out.map->mapped ? out.map->prevWorkloadIndex : UINT32_MAX;
        out.previousId = out.recorded < queue.workloads.size() ? queue.workloads[out.recorded].workloadId : 0;
        if (tooiePlayerPriorSlotValid(out.map, c, queue.workloads[c].workloadId, prevFrame.workloads,
            queue.workloads.size(), out.previousId)) out.previous = &queue.workloads[out.recorded].drawData;
        return out;
    };
    const auto &scenes = curFrame.orthographicScenes;
    const auto &previousScenes = prevFrame.orthographicScenes;
    const uint32_t sceneCount = uint32_t(std::min<size_t>(scenes.size(), UINT32_MAX));
    const uint32_t previousCount = uint32_t(std::min<size_t>(previousScenes.size(), UINT32_MAX));
    // RT64 GameFrame::match pairs orthographic scenes by first-projection view + projection difference.
    bool pairKnown = false;
    if (curFrame.matched && sceneCount && previousCount &&
        sceneCount <= tooieOrthoPairingScenes && previousCount <= tooieOrthoPairingScenes) {
        pairKnown = true;
        for (uint32_t i = 0; i < sceneCount && pairKnown; ++i) {
            uint32_t ci = 0;
            const Workload *cw = scenes[i].projections.empty() ? nullptr :
                tooieSceneProjection(queue, scenes[i].projections[0], ci);
            if (!cw || ci >= cw->drawData.viewTransforms.size() || ci >= cw->drawData.projTransforms.size()) {
                pairKnown = false;
                break;
            }
            for (uint32_t j = 0; j < previousCount; ++j) {
                uint32_t pj = 0;
                const Workload *pw = previousScenes[j].projections.empty() ? nullptr :
                    tooieSceneProjection(queue, previousScenes[j].projections[0], pj);
                if (!pw || pj >= pw->drawData.viewTransforms.size() || pj >= pw->drawData.projTransforms.size()) {
                    pairKnown = false;
                    break;
                }
                difference[i * previousCount + j] =
                    matrixDifference(cw->drawData.viewTransforms[ci], pw->drawData.viewTransforms[pj]) +
                    matrixDifference(cw->drawData.projTransforms[ci], pw->drawData.projTransforms[pj]);
            }
        }
        pairKnown = pairKnown && tooiePairScenes(difference, sceneCount, previousCount, paired);
    }
    size_t emitted = 0, lastScene = SIZE_MAX;
    for (uint32_t s = 0; s < sceneCount; ++s) {
        const auto &list = scenes[s].projections;
        if (list.empty()) continue;
        // The first projection mapped in its own workload map carries the mapping RT64 copies to the rest of
        // the scene (rt64_game_frame.cpp matchScene); otherwise the first projection represents it.
        uint32_t position = 0;
        bool cross = false;
        for (size_t k = 0; k < list.size(); ++k) cross |= list[k].workloadIndex != list[0].workloadIndex;
        for (size_t k = 0; k < list.size(); ++k) {
            uint32_t t = 0;
            const uint32_t c = list[k].workloadIndex;
            if (!tooieSceneProjection(queue, list[k], t) || c >= curFrame.frameMap.workloads.size()) continue;
            const auto &m = curFrame.frameMap.workloads[c];
            if (m.mapped && t < m.viewProjections.size() && m.viewProjections[t].mapped) {
                position = uint32_t(k);
                break;
            }
        }
        uint32_t t = 0;
        const Workload *workload = tooieSceneProjection(queue, list[position], t);
        if (!workload) continue;
        const uint32_t c = list[position].workloadIndex;
        const Prior p = prior(c);
        uint32_t group = 0;
        const bool automatic = tooieProjectionGroup(workload->drawData, t, group) && group == G_EX_ID_AUTO;
        if (!census && !(automatic && tooieOrthoSceneInterpolating(workload->drawData, p.map, p.previous, t)))
            continue;
        if (emitted >= tooieOrthoScenesPerPresentation) {
            if (lastScene < projections.size()) projections[lastScene].flags |= ProjectionRow::SceneTruncated;
            break;
        }
        TooieOrthoScene info{};
        info.ordinal = s; info.position = position; info.projections = uint32_t(list.size());
        info.scenes = sceneCount; info.previousScenes = previousCount;
        info.flags = (census ? uint32_t(ProjectionRow::SceneCensus) : 0u) |
            (cross ? uint32_t(ProjectionRow::SceneCrossWorkload) : 0u);
        if (pairKnown) {
            // An unpaired current scene (more scenes now than before) keeps paired_scene UINT32_MAX.
            info.flags |= ProjectionRow::PairKnown;
            info.pairedScene = paired[s];
            uint32_t pt = 0;
            const Workload *pw = paired[s] < previousCount && !previousScenes[paired[s]].projections.empty()
                ? tooieSceneProjection(queue, previousScenes[paired[s]].projections[0], pt) : nullptr;
            if (pw) tooieProjectionGroup(pw->drawData, pt, info.pairedGroupId);
        }
        if (!tooieCollectOrthoScene(presentation, workload->drawData, c, workload->workloadId, p.map, p.previous,
            p.recorded, p.previousId, curWeight, projectionsProcessed, t, info, projections)) {
            if (lastScene < projections.size()) projections[lastScene].flags |= ProjectionRow::SceneTruncated;
            break;
        }
        lastScene = projections.size() - 1;
        ++emitted;
    }
    if (!census) return;
    try { orthoIndices.reserve(tooieOrthoIndicesPerWorkload); } catch (...) { return; }
    top = TooieAutoOrthoTop{};
    for (uint32_t c : curFrame.workloads) {
        if (c >= queue.workloads.size()) continue;
        orthoIndices.clear();
        for (const auto &scene : scenes) {
            for (const auto &indices : scene.projections) {
                uint32_t t = 0;
                if (indices.workloadIndex != c || !tooieSceneProjection(queue, indices, t)) continue;
                if (std::find(orthoIndices.begin(), orthoIndices.end(), t) != orthoIndices.end()) continue;
                if (orthoIndices.size() >= tooieOrthoIndicesPerWorkload) { top.truncated = true; continue; }
                orthoIndices.push_back(t);
            }
        }
        if (orthoIndices.empty()) continue;
        const Workload &workload = queue.workloads[c];
        const Prior p = prior(c);
        tooieCollectAutoOrtho(presentation, workload.drawData, c, workload.workloadId, p.map, p.previous,
            p.recorded, p.previousId, curWeight, prevWeight,
            frameFlags | (workload.paused ? uint32_t(TooiePlayerTransform::Paused) : 0u), transformsProcessed,
            orthoIndices.data(), orthoIndices.size(), top);
    }
    tooieEmitAutoOrtho(top, rows);
}

// Every presentation, ahead of every trace gate: one sink call carrying this presentation's rows.
void tracePlayerRows(const WorkloadQueue &queue, const GameFrame &curFrame, const GameFrame &prevFrame,
    float curWeight, float prevWeight, bool projectionsProcessed, bool transformsProcessed) noexcept {
    const TooiePlayerSink sink = tooiePlayerSink.load(std::memory_order_acquire);
    if (!sink) return;
    static std::vector<TooiePlayerTransform> rows;
    static std::vector<TooiePlayerProjection> projections;
    static uint64_t presentation = 0;
    try {
        // The witness rows have their own room after the unchanged player caps.
        rows.reserve(tooiePlayerRowsPerPresentation + tooieAutoOrthoRowsPerPresentation);
        projections.reserve(tooiePlayerProjectionsPerPresentation + tooieOrthoScenesPerPresentation);
    } catch (...) { return; }
    rows.clear();
    projections.clear();
    ++presentation;
    const uint32_t frameFlags = (curFrame.matched ? uint32_t(TooiePlayerTransform::CurrentMatched) : 0u) |
        (prevFrame.matched ? uint32_t(TooiePlayerTransform::PreviousMatched) : 0u);
    // All player workloads first, then representatives across all workloads, then spare duplicate matrices.
    // Supplemental roots can only use remaining capacity; all existing caps remain unchanged.
    constexpr unsigned playerPass = 0u, representativePass = 1u, passCount = 3u;
    for (unsigned pass = playerPass; pass < passCount; ++pass) {
        const bool supplementalRoots = pass != playerPass;
        const bool representativesOnly = pass == representativePass;
        for (uint32_t c : curFrame.workloads) {
            if (c >= queue.workloads.size()) continue;
            const Workload &workload = queue.workloads[c];
            const GameFrameMap::WorkloadMap *map = c < curFrame.frameMap.workloads.size()
                ? &curFrame.frameMap.workloads[c] : nullptr;
            const uint32_t recorded = map && map->mapped ? map->prevWorkloadIndex : UINT32_MAX;
            const uint64_t previousId = recorded < queue.workloads.size() ? queue.workloads[recorded].workloadId : 0;
            const bool prior = tooiePlayerPriorSlotValid(map, c, workload.workloadId, prevFrame.workloads,
                queue.workloads.size(), previousId);
            const size_t firstAdded = rows.size();
            tooieCollectPlayerRows(presentation, workload.drawData, c, workload.workloadId, map,
                prior ? &queue.workloads[recorded].drawData : nullptr, recorded, previousId, curWeight, prevWeight,
                frameFlags | (workload.paused ? uint32_t(TooiePlayerTransform::Paused) : 0u),
                projectionsProcessed, transformsProcessed, rows, projections, supplementalRoots, representativesOnly);
            for (size_t i = firstAdded; i < rows.size(); ++i) {
                auto &row = rows[i];
                if (row.group_id >= tooieTransitionIdStart && row.group_id < tooieTransitionIdEnd &&
                    !(row.group_id & 0xFFu))
                    row.transition_source = tooieTransitionSourceDraw(workload.drawData, workload.fbPairs,
                        workload.fbPairCount, row.index, projectionsProcessed);
            }
        }
    }
    traceOrthoWitness(queue, curFrame, prevFrame, presentation, curWeight, prevWeight, frameFlags,
        projectionsProcessed, transformsProcessed, rows, projections);
    if (!rows.empty() || !projections.empty()) sink(rows.data(), rows.size(), projections.data(), projections.size());
}
} // namespace

void tooieScreenXTraceSetLogDirectory(const std::filesystem::path &directory) noexcept {
    try { screenXTraceDirectory = directory; }
    catch (...) { screenXTraceDirectory.clear(); }
}

void tooieScreenXTraceArm() noexcept {
    screenXTraceArm.fetch_add(1, std::memory_order_release);
}

void tooieMatrixTraceFrame(const WorkloadQueue &queue, const GameFrame &curFrame,
    const GameFrame &prevFrame, float curFrameWeight, float prevFrameWeight,
    bool projectionsProcessed, bool transformsProcessed) noexcept {
    // F4 player correspondence (rt64_player_rows.hpp): every presentation, before every gate below.
    tracePlayerRows(queue, curFrame, prevFrame, curFrameWeight, prevFrameWeight,
        projectionsProcessed, transformsProcessed);
    // L05 F4 run (bridge-domain +129, player_boundary.c): ONE bounded run per session, started by the first accepted
    // F4 (tooieL05BridgeArm), independent of TOOIE_MATRIX_TRACE. Every presentation of the run is counted; F4 presses
    // during or after it neither restart nor queue another. Each workload is counted once by its monotonic workload ID
    // (rt64_state.cpp State::advanceWorkload); a skipped ID, out-of-queue index, out-of-order workload or unresolvable
    // group is coverage this counter did not see. complete=1 only on the run's last presentation with presentations,
    // workloads and player worlds above zero and every coverage loss zero. Diagnostic only; BK has no counterpart.
    {
        using tooie::rt64_trace::OneShot;
        static OneShot l05Run;
        struct BridgeOuterTotals {
            uint64_t presentations = 0, visits = 0, workloads = 0, gaps = 0, missing = 0, reordered = 0;
            uint64_t worlds = 0, players = 0, unresolved = 0, hits = 0, lastId = 0, firstId = 0, firstHitWorkload = 0;
            uint64_t startUs = 0;
            uint32_t armsAtStart = 0, firstHitIndex = 0, firstHitGroup = 0;
            bool seen = false;
        };
        static BridgeOuterTotals l05;
        const uint32_t arms = tooieL05BridgeArm.load(std::memory_order_acquire);
        const uint32_t index = l05Run.next(arms != 0);
        if (index != OneShot::idle) {
            const uint64_t nowUs = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
            if (!index) {
                l05.armsAtStart = arms;
                l05.startUs = nowUs;
            }
            ++l05.presentations;
            const bool seenBefore = l05.seen;
            const uint64_t countedBefore = l05.lastId;
            for (uint32_t w : curFrame.workloads) {
                if (w >= queue.workloads.size()) { ++l05.missing; continue; }
                ++l05.visits;
                const Workload &workload = queue.workloads[w];
                const uint64_t id = workload.workloadId;
                if (seenBefore && id <= countedBefore) continue;               // counted in an earlier presentation
                if (l05.seen && id <= l05.lastId) { ++l05.reordered; continue; } // at or behind an ID counted this presentation
                if (l05.seen && id > l05.lastId + 1u) l05.gaps += id - l05.lastId - 1u;
                if (!l05.seen) l05.firstId = id;
                l05.seen = true;
                l05.lastId = id;
                ++l05.workloads;
                TooieBridgeOuterCount count;
                tooieCountBridgePlayerOuter(workload.drawData, count);
                l05.worlds += count.worlds;
                l05.players += count.players;
                l05.unresolved += count.unresolved;
                if (count.hits && !l05.hits) {
                    l05.firstHitIndex = index;
                    l05.firstHitWorkload = id;
                    l05.firstHitGroup = count.firstId;
                }
                l05.hits += count.hits;
            }
            const bool lastPresentation = index == OneShot::duration - 1u;
            if (lastPresentation || index % 11 == 0) {
                const bool complete = lastPresentation && l05.presentations && l05.workloads && l05.players &&
                    !l05.gaps && !l05.missing && !l05.reordered && !l05.unresolved;
                std::fprintf(stderr,
                    "TOOIE_L05_BRIDGE129 trigger=f4 run_presentation=%u final=%u complete=%u arms_at_start=%u arms=%u "
                    "start_us=%llu now_us=%llu first_workload=%llu last_workload=%llu presentations=%llu workload_visits=%llu "
                    "workloads=%llu id_gaps=%llu missing=%llu reordered=%llu worlds=%llu player_worlds=%llu unresolved=%llu "
                    "hits=%llu first_hit_presentation=%u first_hit_workload=%llu first_hit_gid=%08x\n",
                    index, unsigned(lastPresentation), unsigned(complete), l05.armsAtStart, arms,
                    (unsigned long long)l05.startUs, (unsigned long long)nowUs,
                    (unsigned long long)l05.firstId, (unsigned long long)l05.lastId,
                    (unsigned long long)l05.presentations, (unsigned long long)l05.visits,
                    (unsigned long long)l05.workloads, (unsigned long long)l05.gaps,
                    (unsigned long long)l05.missing, (unsigned long long)l05.reordered,
                    (unsigned long long)l05.worlds, (unsigned long long)l05.players, (unsigned long long)l05.unresolved,
                    (unsigned long long)l05.hits, l05.firstHitIndex,
                    (unsigned long long)l05.firstHitWorkload, l05.firstHitGroup);
            }
        }
    }

    static tooie::rt64_trace::Window screenWindow;
    auto &screenCalls = screenWindow.calls;
    const uint32_t screenArm = screenXTraceArm.load(std::memory_order_acquire);
    if (const uint32_t slot = screenWindow.request(screenArm)) {
        screenXTraceFile.close();
        cameraTraceFile.close();
        edgeTraceFile.close();
        screenXTraceBytes = 0;
        cameraTraceBytes = 0;
        edgeTraceBytes = 0;
        if (!screenXTraceDirectory.empty()) {
            try {
                screenXTraceFile.open(screenXTraceDirectory /
                    ("screen-xy-trace-" + std::to_string(slot) + ".csv"),
                    std::ios::out | std::ios::trunc);
                if (screenXTraceFile) {
                    constexpr char header[] = "sample,weight,workload_id,previous_workload_id,slot,"
                        "world,projection,world_group,projection_group,physical,vertices,sampled,"
                        "mixed_projection,world_mapped,previous_world,projection_mapped,previous_projection,"
                        "raw_x,raw_y,final_x,final_y,model_x,model_y,camera_x,camera_y,"
                        "world_tx,world_ty,world_tz,capture_generation\n";
                    screenXTraceFile.write(header, sizeof(header) - 1);
                    screenXTraceBytes = sizeof(header) - 1;
                }
            } catch (...) { screenXTraceFile.close(); }
            try {
                cameraTraceFile.open(screenXTraceDirectory /
                    ("camera-history-" + std::to_string(slot) + ".csv"),
                    std::ios::out | std::ios::trunc);
                if (cameraTraceFile) {
                    std::string header = "sample,weight,workload_id,previous_workload_id,projection,mapped,previous_projection,processed,scene_kind,scene,framebuffer_pair,projection_slot,capture_generation";
                    for (const char *name : {"view", "raw", "prior", "final"})
                        for (int row = 0; row < 4; ++row)
                            for (int col = 0; col < 4; ++col)
                                header += "," + std::string(name) + std::to_string(row) + std::to_string(col);
                    header += '\n';
                    cameraTraceFile.write(header.data(), header.size());
                    cameraTraceBytes = header.size();
                }
            } catch (...) { cameraTraceFile.close(); }
            try {
                edgeTraceFile.open(screenXTraceDirectory /
                    ("triangle-edges-" + std::to_string(slot) + ".csv"),
                    std::ios::out | std::ios::trunc);
                if (edgeTraceFile) {
                    constexpr char header[] =
                        "kind,rank,sample,weight,capture_generation,workload_id,"
                        "previous_workload_id,workload_slot,triangles_total,scan_first,"
                        "scan_count,skipped_w,triangle,vertex_a,vertex_b,world_a,world_b,"
                        "physical_a,physical_b,group_a,group_b,previous_world_a,"
                        "previous_world_b,projection_a,projection_b,raw_ax,raw_ay,raw_aw,"
                        "raw_bx,raw_by,raw_bw,final_ax,final_ay,final_aw,final_bx,"
                        "final_by,final_bw,raw_length,final_length,growth,ratio\n";
                    edgeTraceFile.write(header, sizeof(header) - 1);
                    edgeTraceBytes = sizeof(header) - 1;
                }
            } catch (...) { edgeTraceFile.close(); }
        }
    }
    if (screenCalls < 420) {
        traceCamera(queue, curFrame, screenCalls, curFrameWeight, projectionsProcessed, screenWindow.generation);
        traceF4Edges(queue, curFrame, screenCalls, curFrameWeight,
            projectionsProcessed, transformsProcessed, screenWindow.generation);
        traceScreenX(queue, curFrame, screenCalls++, curFrameWeight,
            projectionsProcessed, transformsProcessed, screenWindow.generation);
    }
    if (screenCalls == 420) {
        screenXTraceFile.close();
        cameraTraceFile.close();
        edgeTraceFile.close();
    }

    static const bool logoTrace = [] {
        const char* value = std::getenv("TOOIE_LOGO_TRACE");
        return value && std::string_view(value) == "1";
    }();
    static uint32_t logoCalls = 0;
    if (logoTrace && logoCalls++ < 3600) {
        // Dense observations of the small startup workloads only. This follows
        // local position -> model -> projection -> native viewport Y and
        // separates camera interpolation from model interpolation. It does not
        // assume a particular model address identifies a logo or change draws.
        for (uint32_t w : curFrame.workloads) {
            if (w >= queue.workloads.size()) continue;
            const Workload& workload = queue.workloads[w];
            const DrawData& data = workload.drawData;
            if (data.worldTransforms.size() > 8 || data.vertexCount() > 4096) continue;
            struct Bounds {
                unsigned count = 0;
                double sum = 0;
                float low = INFINITY, high = -INFINITY;
                void add(float y) {
                    ++count; sum += y; low = std::min(low, y); high = std::max(high, y);
                }
            };
            std::array<std::array<Bounds, 4>, 8> bounds{};
            std::array<uint32_t, 8> projectionIds{};
            for (uint32_t v = 0; v < data.vertexCount(); ++v) {
                if (v >= data.viewProjIndices.size() || size_t(v) * 3 + 2 >= data.posFloats.size()) continue;
                const uint32_t m = data.worldIndices[v], p = data.viewProjIndices[v];
                if (m >= data.worldTransforms.size() || p >= data.viewProjTransforms.size() || p >= data.rspViewports.size()) continue;
                projectionIds[m] = p;
                const auto& rawWorld = data.worldTransforms[m];
                const auto& finalWorld = transformsProcessed && m < data.lerpWorldTransforms.size()
                    ? data.lerpWorldTransforms[m] : rawWorld;
                const auto& rawProjection = data.viewProjTransforms[p];
                const auto& finalProjection = projectionsProcessed && p < data.modViewProjTransforms.size()
                    ? data.modViewProjTransforms[p] : rawProjection;
                const auto& viewport = data.rspViewports[p];
                const size_t offset = size_t(v) * 3;
                const hlslpp::float4 rawLocal(data.posFloats[offset], data.posFloats[offset + 1], data.posFloats[offset + 2], 1.0f);
                auto finalLocal = rawLocal;
                if (offset + 2 < data.velFloats.size()) {
                    finalLocal -= hlslpp::float4(data.velFloats[offset], data.velFloats[offset + 1], data.velFloats[offset + 2], 0.0f) * (1.0f - curFrameWeight);
                }
                const hlslpp::float4 points[4] = {
                    hlslpp::mul(hlslpp::mul(rawLocal, rawWorld), rawProjection),
                    hlslpp::mul(hlslpp::mul(finalLocal, finalWorld), finalProjection),
                    hlslpp::mul(hlslpp::mul(finalLocal, finalWorld), rawProjection),
                    hlslpp::mul(hlslpp::mul(rawLocal, rawWorld), finalProjection)
                };
                for (unsigned kind = 0; kind < 4; ++kind) {
                    if (std::fabs(float(points[kind].w)) < 0.0001f) continue;
                    const float y = float(viewport.translate.y) - float(viewport.scale.y) * float(points[kind].y) / float(points[kind].w);
                    if (std::isfinite(y)) bounds[m][kind].add(y);
                }
            }
            for (uint32_t m = 0; m < data.worldTransforms.size(); ++m) {
                if (!bounds[m][0].count || !bounds[m][1].count || !bounds[m][2].count || !bounds[m][3].count) continue;
                const auto& raw = bounds[m][0]; const auto& final = bounds[m][1];
                const auto& model = bounds[m][2]; const auto& camera = bounds[m][3];
                const auto& viewport = data.rspViewports[projectionIds[m]];
                std::fprintf(stderr,
                    "TOOIE_LOGO_TRACE call=%u workload=%llu fb=%08x w=%u m=%u p=%u cw=%.6f gid=%08x verts=%u "
                    "raw_y=%.6f final_y=%.6f model_y=%.6f camera_y=%.6f raw_bounds=%.6f,%.6f final_bounds=%.6f,%.6f viewport_y=%.6f,%.6f\n",
                    logoCalls - 1, static_cast<unsigned long long>(workload.workloadId),
                    workload.fbPairCount ? workload.fbPairs[workload.fbPairCount - 1].colorImage.address : 0,
                    w, m, projectionIds[m],
                    curFrameWeight, worldGroupId(data, m), raw.count,
                    raw.sum / raw.count, final.sum / final.count, model.sum / model.count, camera.sum / camera.count,
                    raw.low, raw.high, final.low, final.high, float(viewport.scale.y), float(viewport.translate.y));
            }
        }
    }

    static const bool enabled = [] {
        const char *value = std::getenv("TOOIE_MATRIX_TRACE");
        return value && std::string_view(value) == "1";
    }();
    if (!enabled) return;
    static const uint32_t start = [] {
        const char *value = std::getenv("TOOIE_MATRIX_TRACE_START");
        if (!value || !*value) return uint32_t{0};
        uint32_t parsed = 0;
        for (const char *digit = value; *digit; ++digit) {
            if (*digit < '0' || *digit > '9' || parsed > (1000000u - uint32_t(*digit - '0')) / 10u)
                return uint32_t{0};
            parsed = parsed * 10u + uint32_t(*digit - '0');
        }
        return parsed;
    }();
    static std::atomic<uint32_t> renderCalls{0};
    const uint32_t call = renderCalls.fetch_add(1, std::memory_order_relaxed);
    if (call < start) return;
    const uint32_t sampleCall = call - start;
    // Eleven is coprime to common 6/9 presentation-to-guest ratios, so the
    // bounded samples traverse interpolation phases instead of aliasing one.
    if (sampleCall >= 3300 || sampleCall % 11 != 0) return;

    TraceSummary summary{};
    for (const GameScene &scene : curFrame.perspectiveScenes)
        traceProjection(queue, curFrame, scene, curFrameWeight, projectionsProcessed, summary);
    for (const GameScene &scene : curFrame.orthographicScenes)
        traceProjection(queue, curFrame, scene, curFrameWeight, projectionsProcessed, summary);

    for (uint32_t w : curFrame.workloads) {
        if (w >= queue.workloads.size()) continue;
        const DrawData &data = queue.workloads[w].drawData;
        const GameFrameMap::WorkloadMap *workloadMap = w < curFrame.frameMap.workloads.size()
            ? &curFrame.frameMap.workloads[w] : nullptr;
        const DrawData *previousData = nullptr;
        if (workloadMap && workloadMap->mapped &&
            workloadMap->prevWorkloadIndex < queue.workloads.size())
            previousData = &queue.workloads[workloadMap->prevWorkloadIndex].drawData;
        for (uint32_t index = 0; index < data.worldTransforms.size(); ++index) {
            ++summary.worlds;
            const auto &raw = data.worldTransforms[index];
            const bool finalAvailable = transformsProcessed && index < data.lerpWorldTransforms.size();
            if (transformsProcessed && !finalAvailable) ++summary.missingWorldFinals;
            const auto &final = finalAvailable ? data.lerpWorldTransforms[index] : raw;
            summary.worldFinalDeltaMax = std::max(summary.worldFinalDeltaMax,
                maxAbsDifference(final, raw));
            if (!previousData || index >= workloadMap->transforms.size()) continue;
            const auto &map = workloadMap->transforms[index];
            if (!map.mapped || map.prevTransformIndex >= previousData->worldTransforms.size()) continue;
            ++summary.mappedWorlds;
            const auto &previous = previousData->worldTransforms[map.prevTransformIndex];
            summary.worldSourceDeltaMax = std::max(summary.worldSourceDeltaMax,
                maxAbsDifference(raw, previous));
            const auto endpoint = map.rigidBody.lerp(1.0f, previous, raw, true);
            const auto priorEndpoint = map.rigidBody.lerp(0.0f, previous, raw, true);
            const float endpointError = maxAbsDifference(endpoint, raw);
            summary.worldPriorEndpointMax = std::max(summary.worldPriorEndpointMax,
                maxAbsDifference(priorEndpoint, previous));
            if (endpointError >= summary.worldCurrentEndpointMax) {
                summary.worldCurrentEndpointMax = endpointError;
                auto &sample = summary.worstWorldEndpoint;
                sample.workload = w; sample.index = index;
                sample.previous = map.prevTransformIndex;
                if (index < data.worldTransformGroups.size()) {
                    const uint32_t groupIndex = data.worldTransformGroups[index];
                    if (groupIndex < data.transformGroups.size())
                        sample.group = data.transformGroups[groupIndex].matrixId;
                }
                sample.rawX = raw[3][0]; sample.rawY = raw[3][1]; sample.rawZ = raw[3][2];
                sample.finalX = endpoint[3][0]; sample.finalY = endpoint[3][1]; sample.finalZ = endpoint[3][2];
            }
        }
    }

    // One bounded line of guest-derived matrix summaries per sampled presentation.
    // Redirect stderr in a disposable startup run; no images or frame dumps are emitted.
    std::fprintf(stderr,
        "TOOIE_MATRIX_TRACE call=%u cw=%.5f pw=%.5f prev_frame_match=%u proj_process=%u world_process=%u "
        "p=%u pm=%u pe=%u pe_max=%.6g pprev_err=%.6g psplit=%.6g psrc_delta=%.6g pfinal_delta=%.6g "
        "p0=%u:%u gid=%08x prev=%u raw_t=%.4g,%.4g,%.4g final_t=%.4g,%.4g,%.4g "
        "w=%u wm=%u wmissing=%u wend_max=%.6g wprev_err=%.6g wsrc_delta=%.6g wfinal_delta=%.6g "
        "wend=%u:%u gid=%08x prev=%u raw_t=%.4g,%.4g,%.4g end_t=%.4g,%.4g,%.4g\n",
        call, curFrameWeight, prevFrameWeight, unsigned(prevFrame.matched),
        unsigned(projectionsProcessed), unsigned(transformsProcessed),
        summary.projections, summary.mappedProjections, summary.projectionEndpointChecks,
        summary.projectionEndpointMax, summary.projectionPriorEndpointMax,
        summary.projectionSplitGapMax, summary.projectionSourceDeltaMax,
        summary.projectionFinalDeltaMax,
        summary.firstProjection.workload, summary.firstProjection.index,
        summary.firstProjection.group, summary.firstProjection.previous,
        summary.firstProjection.rawX, summary.firstProjection.rawY,
        summary.firstProjection.rawZ, summary.firstProjection.finalX,
        summary.firstProjection.finalY, summary.firstProjection.finalZ,
        summary.worlds, summary.mappedWorlds, summary.missingWorldFinals,
        summary.worldCurrentEndpointMax, summary.worldPriorEndpointMax,
        summary.worldSourceDeltaMax, summary.worldFinalDeltaMax,
        summary.worstWorldEndpoint.workload, summary.worstWorldEndpoint.index,
        summary.worstWorldEndpoint.group, summary.worstWorldEndpoint.previous,
        summary.worstWorldEndpoint.rawX, summary.worstWorldEndpoint.rawY,
        summary.worstWorldEndpoint.rawZ, summary.worstWorldEndpoint.finalX,
        summary.worstWorldEndpoint.finalY, summary.worstWorldEndpoint.finalZ);
    TriangleSummary triangles{};
    traceTriangleEdges(queue, curFrame, sampleCall / 11, curFrameWeight,
        transformsProcessed, triangles);
    std::fprintf(stderr,
        "TOOIE_TRI_TRACE call=%u checked=%u skipped=%u max_ratio=%.6g max_growth_any=%.6g "
        "w=%u tri=%u v=%u,%u m=%u,%u gid=%08x,%08x raw_len=%.6g final_len=%.6g "
        "ratio_edge_growth=%.6g prev_same_local_len=%.6g prev_valid=%u prev_local_reliable=%u vel_edge=%u\n",
        call, triangles.checked, triangles.skipped, triangles.maxRatio,
        triangles.maxGrowthAny, triangles.workload, triangles.triangle,
        triangles.firstVertex, triangles.secondVertex,
        triangles.firstMatrix, triangles.secondMatrix,
        triangles.firstGroup, triangles.secondGroup,
        triangles.rawLength, triangles.finalLength,
        triangles.finalLength - triangles.rawLength,
        triangles.previousSameLocalLength,
        unsigned(triangles.previousValid),
        unsigned(triangles.previousLocalReliable),
        unsigned(triangles.edgeVelocityUsed));
    // The first startup logos draw only 3-5 world matrices. Detail at a
    // coarser stride gives all parts and their map provenance within 155 rows.
    if (sampleCall <= 990 && sampleCall % 33 == 0)
        traceWorldDetails(queue, curFrame, call, transformsProcessed);
}

} // namespace RT64
