
// ================================================================================
// -----------------[ TELEGRAM SOURCE ]-----------------
// * BOT:     t.me/imguisource_bot
// * CHANNEL: t.me/ImGui_Source_FIXNEY (ImGui Source)
// * CH 2:    t.me/il2cpp_src (shit src 🧨)
// -----------------------------------------------------
// ================================================================================

// skeleton.hpp
// Bone-based ESP for Unity 6 ARM64 il2cpp: resolves CharacterBindings on the
// player's model part, caches field/dictionary offsets + HumanBodyBones layout,
// and batch-reads dictionary entries before decoding each bone Transform.

#pragma once

#include "../other/memory.hpp"
#include "game.hpp"

#ifndef G_SW_DECLARED
#define G_SW_DECLARED
extern float g_sw, g_sh;
#endif

#include "player.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace skeleton {

inline constexpr int kBoneCount = 19;

// {from, to} index pairs into Pose::positions.
inline constexpr int kLinks[][2] = {
    {0, 1},  {1, 2},  {2, 3},  {3, 4},   // head->neck->chest->spine->hips
    {2, 8},  {8, 7},  {7, 6},  {6, 5},   // chest->R-shoulder->R-elbow->R-wrist->R-hand
    {2, 12}, {12,11}, {11,10}, {10, 9},  // chest->L-shoulder->L-elbow->L-wrist->L-hand
    {4, 15}, {15,14}, {14,13},           // hips->R-thigh->R-knee->R-foot
    {4, 18}, {18,17}, {17,16}            // hips->L-thigh->L-knee->L-foot
};
inline constexpr int kLinkCount = 18;

// HumanBodyBones dictionary keys.
// layout 0 = standard Unity enum (Right* values on the right-side slots).
// layout 1 = alternate enum where shoulders/arms are shifted by +2 and R/L
//            are ordered right-first.
inline constexpr int kKeys[2][kBoneCount] = {
    {10, 9, 8, 7, 0, 18, 16, 14, 12, 17, 15, 13, 11, 6, 4, 2, 5, 3, 1},
    {11,10, 8, 7, 0, 18, 16, 14, 12, 19, 17, 15, 13, 5, 3, 1, 6, 4, 2}
};

struct Pose {
    std::array<Vector3, kBoneCount> positions{};
    std::array<bool,    kBoneCount> valid{};
    int valid_count = 0;
};

// il2cpp ARM64 Dictionary<int,Transform> entry layout (Unity 2022/6):
//   +0x00 int32 hashCode
//   +0x04 int32 next
//   +0x08 int32 key
//   +0x0C int32 _pad
//   +0x10 uint64 value  (managed Transform* pointer)
struct DictEntry {
    int32_t  hash_code;
    int32_t  next;
    int32_t  key;
    int32_t  pad;
    uint64_t value;
};
static_assert(sizeof(DictEntry) == 0x18, "il2cpp Dictionary Entry stride must be 0x18");

struct Cache {
    int      pid          = -1;
    int      bindings_off = -1;  // field offset inside model part -> CharacterBindings
    int      dict_off     = -1;  // field offset inside CharacterBindings -> Dictionary
    int      bone_layout  = -1;  // 0 or 1 -> kKeys index
};
inline Cache g_cache;

// -------------------------------------------------------------------------
// Dictionary helpers.
//
// il2cpp Dictionary layout (64-bit, fields start at +0x10):
//   +0x10 int[]   _buckets
//   +0x18 Entry[] _entries
//   +0x20 int32   _count
// Il2CppArray layout:
//   +0x18 int32   max_length
//   +0x20 data[]
//
// NOTE: entry data at _entries+0x20 starts with Entry[0].hashCode+next, not a
// pointer.  Never require that word to look like a pointer: it is exactly the
// bug that made every valid dictionary look invalid.
// -------------------------------------------------------------------------
inline bool is_dict_candidate(uint64_t candidate, int max_entries = 512) {
    if (!plausible(candidate)) return false;

    const int32_t n = rpm<int32_t>(candidate + 0x20);
    if (n < 1 || n > max_entries) return false;

    const uint64_t entries_arr = rpm<uint64_t>(candidate + 0x18);
    if (!plausible(entries_arr)) return false;

    const int32_t cap = rpm<int32_t>(entries_arr + 0x18);
    if (cap < n || cap > max_entries * 4) return false;

    return true;
}

inline bool read_dict_entries(uint64_t dict, std::vector<DictEntry>& entries,
                              int max_entries = 512) {
    if (!plausible(dict)) return false;

    const int32_t count = rpm<int32_t>(dict + 0x20);
    if (count < 1 || count > max_entries) return false;

    const uint64_t entries_arr = rpm<uint64_t>(dict + 0x18);
    if (!plausible(entries_arr)) return false;

    const int32_t cap = rpm<int32_t>(entries_arr + 0x18);
    if (cap < count || cap > max_entries * 4) return false;

    // Used entries live in [0, count); free entries live after count.
    entries.resize(static_cast<size_t>(count));
    if (!mem_read(entries_arr + 0x20, entries.data(),
                  entries.size() * sizeof(DictEntry))) return false;
    return true;
}

inline void score_bone_keys(const std::vector<DictEntry>& entries,
                            int& hits0, int& hits1) {
    hits0 = 0;
    hits1 = 0;
    for (const auto& e : entries) {
        if (e.hash_code < 0 || !plausible(e.value)) continue;
        for (int j = 0; j < kBoneCount; ++j) {
            if (kKeys[0][j] == e.key) { ++hits0; break; }
        }
        for (int j = 0; j < kBoneCount; ++j) {
            if (kKeys[1][j] == e.key) { ++hits1; break; }
        }
    }
}

// A real bone dictionary has at least a few HumanBodyBones keys whose values
// are managed Transform pointers.  This rejects unrelated dictionaries that
// happen to pass the structural check.
inline bool is_bones_dict(uint64_t dict) {
    std::vector<DictEntry> entries;
    if (!read_dict_entries(dict, entries)) return false;
    int hits0 = 0, hits1 = 0;
    score_bone_keys(entries, hits0, hits1);
    return std::max(hits0, hits1) >= 5;
}

// -------------------------------------------------------------------------
// find_bones_dict: returns the Dictionary<int,Transform> inside bindings.
// Uses g_cache.dict_off if set, else probes 0x08..0xA0.
// -------------------------------------------------------------------------
inline uint64_t find_bones_dict(uint64_t bindings) {
    if (!plausible(bindings)) return 0;

    if (g_cache.dict_off >= 0) {
        const uint64_t candidate = rpm<uint64_t>(bindings + uint64_t(g_cache.dict_off));
        if (is_bones_dict(candidate)) return candidate;
        g_cache.dict_off = -1;
        diag::log("SKEL", "dict cache stale, re-probing");
    }

    for (int off = 0x08; off <= 0xA0; off += 8) {
        const uint64_t candidate = rpm<uint64_t>(bindings + uint64_t(off));
        if (is_bones_dict(candidate)) {
            g_cache.dict_off = off;
            diag::log("SKEL", "dict found +0x%x dict=0x%llx", off,
                      (unsigned long long)candidate);
            return candidate;
        }
    }
    return 0;
}

// -------------------------------------------------------------------------
// find_character_bindings:
//   Walks player->parts list, finds the model part (by TypeInfo match),
//   then scans its fields (0x08..0x100) for CharacterBindings object.
//   Inner probe finds the bone Dictionary and validates at least 5 bone keys.
// -------------------------------------------------------------------------
inline uint64_t find_character_bindings(uint64_t player) {
    if (g_cache.pid != proc::pid) {
        g_cache = {};
        g_cache.pid = proc::pid;
    }

    const uint64_t container = rpm<uint64_t>(player + v100::player_parts);
    const uint64_t list      = rpm<uint64_t>(container + v100::parts_list);
    const int32_t  count     = rpm<int32_t>(list + v100::list_count);
    const uint64_t array     = rpm<uint64_t>(list + v100::list_items);
    const int32_t  length    = rpm<int32_t>(array + v100::array_length);

    static long long s_last_diag = 0;
    const bool do_diag = diag::every(s_last_diag, 2000);

    if (!plausible(container) || !plausible(list) || !plausible(array) ||
        count <= 0 || count > 64 || length < count || length > 256) {
        if (do_diag)
            diag::log("SKEL", "parts invalid: cont=0x%llx list=0x%llx arr=0x%llx cnt=%d len=%d",
                      (unsigned long long)container, (unsigned long long)list,
                      (unsigned long long)array, count, length);
        return 0;
    }

    const uint64_t model_class = rpm<uint64_t>(proc::lib + v100::model_typeinfo);
    if (!model_class && do_diag)
        diag::log("SKEL", "model_typeinfo=0 libil2cpp=0x%llx off=0x%llx",
                  (unsigned long long)proc::lib,
                  (unsigned long long)v100::model_typeinfo);

    for (int i = 0; i < count; ++i) {
        const uint64_t part = rpm<uint64_t>(array + v100::array_data + uint64_t(i) * 8);
        if (!model_class || !exact_class(part, model_class)) continue;

        // Fast path: cached bindings offset.  Validate it really still contains
        // the bone dictionary; if not, drop the cache and re-probe.
        if (g_cache.bindings_off >= 0) {
            const uint64_t cached = rpm<uint64_t>(part + uint64_t(g_cache.bindings_off));
            if (plausible(cached) && find_bones_dict(cached)) return cached;
            g_cache.bindings_off = -1;
            g_cache.dict_off = -1;
            if (do_diag)
                diag::log("SKEL", "cached bindings off=+0x%x stale, re-probing",
                          g_cache.bindings_off);
        }

        // Probe: scan part fields 0x08..0x100 for CharacterBindings.
        // Then scan bindings fields 0x08..0xA0 for the bone dictionary.
        for (int boff = 0x08; boff <= 0x100; boff += 8) {
            const uint64_t bindings = rpm<uint64_t>(part + uint64_t(boff));
            if (!plausible(bindings)) continue;

            const uint64_t dict = find_bones_dict(bindings);
            if (dict) {
                g_cache.bindings_off = boff;
                diag::log("SKEL", "FOUND part[%d]=0x%llx bindings=+0x%x dict=+0x%x dict=0x%llx",
                          i, (unsigned long long)part, boff, g_cache.dict_off,
                          (unsigned long long)dict);
                return bindings;
            }
        }

        if (do_diag) {
            diag::log("SKEL", "model part[%d]=0x%llx: no CharacterBindings in 0x08..0x100",
                      i, (unsigned long long)part);
        }
    }

    // Fallback: model TypeInfo can drift between game updates.  Try the usual
    // CharacterBindings field offsets on every part once every 5 seconds.
    static long long s_last_fallback = 0;
    if (diag::every(s_last_fallback, 5000)) {
        static constexpr int kCommonOffsets[] = {0x20, 0x28, 0x18, 0x10, 0x30, 0x38};
        for (int i = 0; i < count; ++i) {
            const uint64_t part = rpm<uint64_t>(array + v100::array_data + uint64_t(i) * 8);
            if (!plausible(part)) continue;

            if (g_cache.bindings_off >= 0) {
                const uint64_t cached = rpm<uint64_t>(part + uint64_t(g_cache.bindings_off));
                if (plausible(cached) && find_bones_dict(cached)) return cached;
            }

            for (int boff : kCommonOffsets) {
                const uint64_t bindings = rpm<uint64_t>(part + uint64_t(boff));
                if (!plausible(bindings)) continue;
                const uint64_t dict = find_bones_dict(bindings);
                if (dict) {
                    g_cache.bindings_off = boff;
                    diag::log("SKEL", "FOUND fallback part[%d]=0x%llx bindings=+0x%x dict=+0x%x dict=0x%llx",
                              i, (unsigned long long)part, boff, g_cache.dict_off,
                              (unsigned long long)dict);
                    return bindings;
                }
            }
        }
        if (do_diag)
            diag::log("SKEL", "find_character_bindings failed parts=%d model_class=0x%llx",
                      count, (unsigned long long)model_class);
    }
    return 0;
}

inline Pose collect_pose(uint64_t player, const Vector3& root) {
    Pose pose{};

    const uint64_t bindings = find_character_bindings(player);
    if (!bindings) return pose;

    const uint64_t dict = find_bones_dict(bindings);
    if (!dict) {
        static long long s_last = 0;
        if (diag::every(s_last, 2000))
            diag::log("SKEL", "bindings=0x%llx dict=0 bindings_off=%d",
                      (unsigned long long)bindings, g_cache.bindings_off);
        return pose;
    }

    std::vector<DictEntry> entries;
    if (!read_dict_entries(dict, entries)) {
        static long long s_last = 0;
        if (diag::every(s_last, 2000))
            diag::log("SKEL", "mem_read dict entries failed dict=0x%llx",
                      (unsigned long long)dict);
        return pose;
    }

    const int32_t count = rpm<int32_t>(dict + 0x20);
    const uint64_t entries_arr = rpm<uint64_t>(dict + 0x18);
    const int32_t capacity = rpm<int32_t>(entries_arr + 0x18);

    int hits0 = 0, hits1 = 0;
    score_bone_keys(entries, hits0, hits1);

    // Prefer the layout with a clear lead; on a tie keep the cached choice.
    int layout;
    if (hits1 > hits0 + 1) layout = 1;
    else if (hits0 > hits1 + 1) layout = 0;
    else layout = (g_cache.bone_layout >= 0 ? g_cache.bone_layout
                                            : (hits1 > hits0 ? 1 : 0));
    g_cache.bone_layout = layout;

    if (std::max(hits0, hits1) < 3) {
        static long long s_last = 0;
        if (diag::every(s_last, 2000))
            diag::log("SKEL", "dict has too few bone keys (h0=%d h1=%d count=%d)",
                      hits0, hits1, count);
        return pose;
    }

    const int* table = kKeys[layout & 1];

    int decoded = 0, skipped_sanity = 0;
    for (const auto& e : entries) {
        if (e.hash_code < 0) continue;

        int slot = -1;
        for (int j = 0; j < kBoneCount; ++j) {
            if (table[j] == e.key) { slot = j; break; }
        }
        if (slot < 0 || pose.valid[slot]) continue;

        if (!plausible(e.value)) continue;
        const uint64_t native = rpm<uint64_t>(e.value + v100::unity_cached_ptr);
        if (!native) continue;

        Vector3 world{};
        if (!player::native_transform_position(native, world)) continue;
        if (!std::isfinite(world.x) || !std::isfinite(world.y) || !std::isfinite(world.z)) continue;

        // Sanity: bone must be within 16m of player root (foot/hip position).
        // Generous enough for outstretched arms/legs, tight enough to reject
        // garbage transforms from a wrong dictionary.
        const float dx = world.x - root.x;
        const float dy = world.y - root.y;
        const float dz = world.z - root.z;
        if (dx * dx + dy * dy + dz * dz > 256.f) {
            ++skipped_sanity;
            continue;
        }
        ++decoded;

        pose.positions[slot] = world;
        pose.valid[slot]     = true;
        ++pose.valid_count;
    }

    static long long s_last_pose = 0;
    if (diag::every(s_last_pose, 2000))
        diag::log("SKEL", "pose valid=%d decoded=%d skipped=%d layout=%d h0=%d h1=%d count=%d cap=%d",
                  pose.valid_count, decoded, skipped_sanity, layout, hits0, hits1,
                  count, capacity);

    return pose;
}

inline Pose resolve(uint64_t player, const Vector3& root) {
    return collect_pose(player, root);
}

} // namespace skeleton
