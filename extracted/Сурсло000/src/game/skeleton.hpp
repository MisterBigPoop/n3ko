#pragma once

#include "../other/memory.hpp"
#include "game.hpp"
#include "player.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

// Заглушка, если размеры экрана не объявлены глобально
#ifndef G_SW_DECLARED
#define G_SW_DECLARED
extern float g_sw, g_sh;
#endif

namespace skeleton {

// Всего костей для отрисовки (голова, шея, руки, ноги и т.д.)
inline constexpr int kBoneCount = 19;

// Связи между костями (индексы откуда -> куда)
// Например: {0, 1} означает линию от головы (0) к шее (1)
inline constexpr int kLinks[][2] = {
    {0, 1},  {1, 2},  {2, 3},  {3, 4},    // Голова -> Шея -> Грудь -> Спина -> Таз
    {2, 8},  {8, 7},  {7, 6},  {6, 5},    // Грудь -> Правое плечо -> Локоть -> Запястье -> Кисть
    {2, 12}, {12,11}, {11,10}, {10, 9},    // Грудь -> Левое плечо -> Локоть -> Запястье -> Кисть
    {4, 15}, {15,14}, {14,13},             // Таз -> Правое бедро -> Колено -> Стопа
    {4, 18}, {18,17}, {17,16}              // Таз -> Левое бедро -> Колено -> Стопа
};
inline constexpr int kLinkCount = 18;

// Ключи для словаря Unity (HumanBodyBones).
// Существует два варианта нумерации в разных версиях движка.
inline constexpr int kKeys[2][kBoneCount] = {
    // Вариант 0 (Стандартный Unity)
    {10, 9, 8, 7, 0, 18, 16, 14, 12, 17, 15, 13, 11, 6, 4, 2, 5, 3, 1},
    // Вариант 1 (Альтернативный)
    {11,10, 8, 7, 0, 18, 16, 14, 12, 19, 17, 15, 13, 5, 3, 1, 6, 4, 2}
};

struct Pose {
    std::array<Vector3, kBoneCount> positions{};
    std::array<bool, kBoneCount> valid{};
    int valid_count = 0;
}; // <--- ИСПРАВЛЕНО: добавлена точка с запятой

// Структура записи в словаре il2cpp
struct DictEntry {
    int32_t  hash_code;
    int32_t  next;
    int32_t  key;
    int32_t  pad;
    uint64_t value; // Указатель на Transform
};
static_assert(sizeof(DictEntry) == 0x18, "Неверный размер DictEntry");

// Кэш для быстрого доступа
struct Cache {
    int pid = -1;
    int bindings_off = -1; // Смещение до CharacterBindings
    int dict_off = -1;     // Смещение до словаря костей
    int bone_layout = -1;  // Какой вариант ключей используется (0 или 1)
};
inline Cache g_cache;

// Проверка: похоже ли это на словарь костей?
inline bool is_dict_candidate(uint64_t candidate, int max_entries = 512) {
    if (!plausible(candidate)) return false;
    const int32_t n = rpm<int32_t>(candidate + 0x20);
    if (n < 1 || n > max_entries) return false;

    const uint64_t entries_arr = rpm<uint64_t>(candidate + 0x18);
    if (!plausible(entries_arr)) return false;

    const int32_t cap = rpm<int32_t>(entries_arr + 0x18);
    return cap >= n && cap <= max_entries * 4;
}

// Чтение всех записей из словаря
inline bool read_dict_entries(uint64_t dict, std::vector<DictEntry>& entries, int max_entries = 512) {
    if (!plausible(dict)) return false;

    const int32_t count = rpm<int32_t>(dict + 0x20);
    if (count < 1 || count > max_entries) return false;

    const uint64_t entries_arr = rpm<uint64_t>(dict + 0x18);
    if (!plausible(entries_arr)) return false;

    const int32_t cap = rpm<int32_t>(entries_arr + 0x18);
    if (cap < count || cap > max_entries * 4) return false;

    entries.resize(static_cast<size_t>(count));
    return mem_read(entries_arr + 0x20, entries.data(), entries.size() * sizeof(DictEntry));
}

// Подсчет совпадений ключей для определения правильного layout'а
inline void score_bone_keys(const std::vector<DictEntry>& entries, int& hits0, int& hits1) {
    hits0 = 0; hits1 = 0;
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

// Проверка: является ли словарь действительно словарем костей
inline bool is_bones_dict(uint64_t dict) {
    std::vector<DictEntry> entries;
    if (!read_dict_entries(dict, entries)) return false;
    int hits0 = 0, hits1 = 0;
    score_bone_keys(entries, hits0, hits1);
    return std::max(hits0, hits1) >= 5; // Должно быть хотя бы 5 совпадений
}

// Поиск словаря внутри объекта CharacterBindings
inline uint64_t find_bones_dict(uint64_t bindings) {
    if (!plausible(bindings)) return 0;

    // Если кэш есть, используем его
    if (g_cache.dict_off >= 0) {
        const uint64_t candidate = rpm<uint64_t>(bindings + uint64_t(g_cache.dict_off));
        if (is_bones_dict(candidate)) return candidate;
        g_cache.dict_off = -1; // Кэш устарел
    }

    // Сканируем поля от 0x08 до 0xA0 в поисках словаря
    for (int off = 0x08; off <= 0xA0; off += 8) {
        const uint64_t candidate = rpm<uint64_t>(bindings + uint64_t(off));
        if (is_bones_dict(candidate)) {
            g_cache.dict_off = off;
            return candidate;
        }
    }
    return 0;
}

// Поиск CharacterBindings в списке частей игрока
inline uint64_t find_character_bindings(uint64_t player) {
    if (g_cache.pid != proc::pid) {
        g_cache = {};
        g_cache.pid = proc::pid;
    }

    // Получаем список частей
    const uint64_t container = rpm<uint64_t>(player + v100::player_parts);
    const uint64_t list      = rpm<uint64_t>(container + v100::parts_list);
    const int32_t  count     = rpm<int32_t>(list + v100::list_count);
    const uint64_t array     = rpm<uint64_t>(list + v100::list_items);

    if (!plausible(container) || !plausible(list) || !plausible(array) || count <= 0 || count > 64) {
        return 0;
    }

    const uint64_t model_class = rpm<uint64_t>(proc::lib + v100::model_typeinfo);

    for (int i = 0; i < count; ++i) {
        const uint64_t part = rpm<uint64_t>(array + v100::array_data + uint64_t(i) * 8);
        if (!model_class || !exact_class(part, model_class)) continue;

        // Быстрый путь через кэш
        if (g_cache.bindings_off >= 0) {
            const uint64_t cached = rpm<uint64_t>(part + uint64_t(g_cache.bindings_off));
            if (plausible(cached) && find_bones_dict(cached)) return cached;
            g_cache.bindings_off = -1;
            g_cache.dict_off = -1;
        }

        // Сканируем поля модели для поиска CharacterBindings
        for (int boff = 0x08; boff <= 0x100; boff += 8) {
            const uint64_t bindings = rpm<uint64_t>(part + uint64_t(boff));
            if (!plausible(bindings)) continue;

            if (find_bones_dict(bindings)) {
                g_cache.bindings_off = boff;
                return bindings;
            }
        }
    }
    return 0;
}

// Главная функция сбора скелета
inline Pose collect_pose(uint64_t player, const Vector3& root) {
    Pose pose{};
    const uint64_t bindings = find_character_bindings(player);
    if (!bindings) return pose;

    const uint64_t dict = find_bones_dict(bindings);
    if (!dict) return pose;

    std::vector<DictEntry> entries;
    if (!read_dict_entries(dict, entries)) return pose;

    int hits0 = 0, hits1 = 0;
    score_bone_keys(entries, hits0, hits1);

    // Выбираем вариант ключей
    int layout = (hits1 > hits0 + 1) ? 1 : 0;
    g_cache.bone_layout = layout;
    const int* table = kKeys[layout & 1];

    // Проходимся по всем записям словаря
    for (const auto& e : entries) {
        if (e.hash_code < 0) continue;

        // Ищем, какой это индекс кости
        int slot = -1;
        for (int j = 0; j < kBoneCount; ++j) {
            if (table[j] == e.key) { slot = j; break; }
        }
        if (slot < 0 || pose.valid[slot]) continue;
        if (!plausible(e.value)) continue;

        // Получаем нативный указатель на Transform
        const uint64_t native = rpm<uint64_t>(e.value + v100::unity_cached_ptr);
        if (!native) continue;

        // Читаем мировую позицию
        Vector3 world{};
        if (!player::native_transform_position(native, world)) continue;
        if (!std::isfinite(world.x) || !std::isfinite(world.y) || !std::isfinite(world.z)) continue;

        // Проверка на "мусор": кость не должна быть дальше 16 метров от игрока
        const float dx = world.x - root.x;
        const float dy = world.y - root.y;
        const float dz = world.z - root.z;
        if (dx*dx + dy*dy + dz*dz > 256.f) continue;

        pose.positions[slot] = world;
        pose.valid[slot]     = true;
        ++pose.valid_count;
    }

    return pose;
}

// Обертка для вызова
inline Pose resolve(uint64_t player, const Vector3& root) {
    return collect_pose(player, root);
}

} // namespace skeleton