#include "habit_garden_record.h"

#include <algorithm>
#include <cstring>

static_assert(sizeof(HabitGardenHabit) == 32);
static_assert(sizeof(HabitGardenBouquet) == 12);
static_assert(sizeof(HabitGardenRecordV1) == 436);
static_assert(sizeof(HabitGardenRecord) == 788);

bool habit_garden_decode_record(const void *data, size_t size, HabitGardenState &garden)
{
    if (size == sizeof(HabitGardenRecordV1)) {
        HabitGardenRecordV1 old;
        std::memcpy(&old, data, size);
        if (old.version != 1 || old.count > old.habits.size()) {
            return false;
        }

        HabitGardenState expanded;
        std::copy_n(old.habits.begin(), old.count, expanded.habits.begin());
        expanded.current = old.current;
        expanded.bouquets = old.bouquets;
        expanded.count = old.count;
        expanded.bouquet_count = old.bouquet_count;
        if (!habit_garden_valid(expanded)) {
            return false;
        }
        garden = expanded;
        return true;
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
