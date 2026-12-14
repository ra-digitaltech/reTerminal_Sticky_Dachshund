#include "habit_garden_record.h"

#include <algorithm>
#include <cstring>

static_assert(sizeof(HabitGardenHabit) == 32);
static_assert(sizeof(HabitGardenLegacyBouquet) == 12);
static_assert(sizeof(HabitGardenRecordV1) == 436);
static_assert(sizeof(HabitGardenRecordV2) == 788);

namespace {
template <size_t Slots>
bool migrate(const void *data, HabitGardenState &garden)
{
    HabitGardenLegacyRecord<Slots> old;
    const auto expected_version = old.version;
    std::memcpy(&old, data, sizeof(old));
    if (old.version != expected_version || old.count > old.habits.size() ||
        old.bouquet_count > old.bouquets.size()) {
        return false;
    }

    HabitGardenState expanded;
    std::copy_n(old.habits.begin(), old.count, expanded.habits.begin());
    expanded.current = {old.current.month, old.current.stems, 0};
    expanded.count = old.count;
    expanded.bouquet_count = old.bouquet_count;
    for (size_t i = 0; i < old.bouquet_count; ++i) {
        expanded.bouquets[i] = {old.bouquets[i].month, old.bouquets[i].stems, 0};
    }
    if (!habit_garden_valid(expanded)) {
        return false;
    }
    garden = expanded;
    return true;
}
}

bool habit_garden_decode_record(const void *data, size_t size, HabitGardenState &garden)
{
    if (size == sizeof(HabitGardenRecordV1)) {
        return migrate<4>(data, garden);
    }
    if (size == sizeof(HabitGardenRecordV2)) {
        return migrate<15>(data, garden);
    }
    if (size != sizeof(HabitGardenRecord)) {
        return false;
    }

    HabitGardenRecord record;
    std::memcpy(&record, data, size);
    if (record.version != kHabitGardenRecordVersion || !habit_garden_valid(record.garden)) {
        return false;
    }
    garden = record.garden;
    return true;
}
