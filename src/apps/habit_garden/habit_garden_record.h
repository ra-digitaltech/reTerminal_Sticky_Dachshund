#pragma once

#include "habit_garden_state.h"

constexpr uint32_t kHabitGardenRecordVersion = 3;

struct HabitGardenLegacyBouquet {
    uint32_t month = 0;
    std::array<uint16_t, static_cast<size_t>(HabitGardenPlant::Count)> stems{};
};

// The old records keep their old field sizes, including the 24-entry collection.
template <size_t Slots>
struct HabitGardenLegacyRecord {
    uint32_t version = Slots == 4 ? 1 : 2;
    std::array<HabitGardenHabit, Slots> habits{};
    HabitGardenLegacyBouquet current{};
    std::array<HabitGardenLegacyBouquet, 24> bouquets{};
    uint8_t count = 0;
    uint8_t bouquet_count = 0;
};

using HabitGardenRecordV1 = HabitGardenLegacyRecord<4>;
using HabitGardenRecordV2 = HabitGardenLegacyRecord<15>;

struct HabitGardenRecord {
    uint32_t version = kHabitGardenRecordVersion;
    HabitGardenState garden{};
};

bool habit_garden_decode_record(const void *data, size_t size, HabitGardenState &garden);
