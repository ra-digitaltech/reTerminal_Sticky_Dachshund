#pragma once

#include "habit_garden_state.h"

constexpr uint32_t kHabitGardenRecordVersion = 2;

// Keep the four-slot layout used by already deployed firmware.
struct HabitGardenRecordV1 {
    uint32_t version = 1;
    std::array<HabitGardenHabit, 4> habits{};
    HabitGardenBouquet current{};
    std::array<HabitGardenBouquet, kHabitGardenBouquetCapacity> bouquets{};
    uint8_t count = 0;
    uint8_t bouquet_count = 0;
};

struct HabitGardenRecord {
    uint32_t version = kHabitGardenRecordVersion;
    HabitGardenState garden{};
};

bool habit_garden_decode_record(const void *data, size_t size, HabitGardenState &garden);
