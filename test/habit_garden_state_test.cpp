#include <cassert>
#include <cstdio>
#include <string_view>

#include "habit_garden_record.h"
#include "habit_garden_state.h"

namespace {
void exercise_capacity()
{
    HabitGardenState garden;
    for (unsigned i = 0; i < 15; ++i) {
        char name[16];
        std::snprintf(name, sizeof(name), "Habit %u", i + 1);
        assert(habit_garden_plant(garden, name, 365, HabitGardenPlant::Sunflower));
    }
    assert(garden.count == 15);
    assert(!habit_garden_plant(garden, "Sixteen", 7, HabitGardenPlant::Rose));
    for (uint32_t day = 20280101; day <= 20280131; ++day) {
        for (size_t i = 0; i < garden.count; ++i) {
            assert(habit_garden_check_in(garden, i, day) == HabitGardenCheckIn::Recorded);
        }
    }
    assert(garden.current.total() == 465);
    assert(habit_garden_advance_month(garden, 20280201));
    assert(garden.bouquets[0].total() == 465);
    assert(habit_garden_valid(garden));
}

template <typename LegacyRecord>
void exercise_saved_garden_upgrade()
{
    LegacyRecord previous;
    previous.count = 4;
    for (size_t i = 0; i < previous.count; ++i) {
        auto &habit = previous.habits[i];
        std::snprintf(habit.name.data(), habit.name.size(), "Habit %u", static_cast<unsigned>(i + 1));
        habit.plant = HabitGardenPlant::Rose;
        habit.bloom_days = 12;
        habit.completed_days = 3;
        habit.last_completed_day = 20280229;
    }
    previous.current = {202802, {0, 4, 0}};
    previous.bouquets[0] = {202801, {1, 3, 0}};
    previous.bouquet_count = 1;

    HabitGardenState upgraded;
    assert(habit_garden_decode_record(&previous, sizeof(previous), upgraded));
    assert(upgraded.count == 4 && upgraded.bouquet_count == 1);
    assert(std::string_view(upgraded.habits[3].name.data()) == "Habit 4");
    assert(upgraded.habits[3].plant == HabitGardenPlant::Rose && upgraded.habits[3].bloom_days == 12);
    assert(upgraded.habits[3].completed_days == 3 && upgraded.habits[3].last_completed_day == 20280229);
    assert(upgraded.current.month == 202802 && upgraded.current.stems == previous.current.stems);
    assert(upgraded.bouquets[0].month == 202801 && upgraded.bouquets[0].stems == previous.bouquets[0].stems);
    assert(upgraded.bouquets[0].achieved == 0);
    assert(habit_garden_check_in(upgraded, 3, 20280229) == HabitGardenCheckIn::AlreadyRecorded);
    assert(habit_garden_plant(upgraded, "Fifth", 10, HabitGardenPlant::Tulip));

    HabitGardenRecord saved{kHabitGardenRecordVersion, upgraded};
    assert(habit_garden_decode_record(&saved, sizeof(saved), upgraded));
    assert(upgraded.count == 5 && upgraded.bouquet_count == 1);
    assert(!habit_garden_decode_record(&saved, sizeof(saved) - 1, upgraded));
    previous.count = 16;
    assert(!habit_garden_decode_record(&previous, sizeof(previous), upgraded));
    assert(upgraded.count == 5 && upgraded.bouquet_count == 1);
}

void exercise_editing_and_harvest()
{
    HabitGardenState garden;
    assert(!habit_garden_plant(garden, "  ", 7, HabitGardenPlant::Rose));
    assert(habit_garden_plant(garden, " Read ", 3, HabitGardenPlant::Rose));
    assert(habit_garden_plant(garden, "Walk", 30, HabitGardenPlant::Sunflower));
    assert(habit_garden_plant(garden, "Stretch", 4, HabitGardenPlant::Tulip));
    assert(!habit_garden_edit(garden, 0, "Walk", 2, HabitGardenPlant::Sunflower));
    assert(habit_garden_check_in(garden, 0, 20270229) == HabitGardenCheckIn::InvalidDate);
    assert(habit_garden_check_in(garden, 0, 20280225) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_check_in(garden, 0, 20280225) == HabitGardenCheckIn::AlreadyRecorded);
    assert(habit_garden_check_in(garden, 0, 20280224) == HabitGardenCheckIn::DateBeforeLastCheckIn);
    assert(habit_garden_edit(garden, 0, "Read a book", 2, HabitGardenPlant::Tulip));
    assert(garden.habits[0].completed_days == 1 && garden.habits[0].last_completed_day == 20280225);
    assert(habit_garden_check_in(garden, 0, 20280229) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_complete(garden.habits[0]));
    assert(habit_garden_check_in(garden, 0, 20280301) == HabitGardenCheckIn::AlreadyComplete);
    assert(habit_garden_edit(garden, 0, "Read a book", 3, HabitGardenPlant::Tulip));
    assert(!habit_garden_complete(garden.habits[0]) && garden.habits[0].completed_days == 2);
    assert(habit_garden_edit(garden, 0, "Read a book", 2, HabitGardenPlant::Tulip));
    assert(habit_garden_delete(garden, 2));
    assert(!habit_garden_delete(garden, 2));
    assert(garden.count == 2 && garden.current.total() == 2);

    HabitGardenHarvest harvest;
    assert(habit_garden_check_in(garden, 1, 20280301, &harvest) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_valid_harvest(harvest));
    assert(harvest.month == 202802 && harvest.count == 1 && harvest.habits[0].completed_days == 2);
    assert(std::string_view(harvest.habits[0].name.data()) == "Read a book");
    assert(harvest.habits[0].plant == HabitGardenPlant::Tulip);
    assert(garden.bouquet_count == 1 && garden.bouquets[0].achieved == 1);
    assert(garden.bouquets[0].total() == 2);
    assert(garden.count == 1 && garden.habits[0].completed_days == 1);
    assert(std::string_view(garden.habits[0].name.data()) == "Walk");
    assert(habit_garden_valid(garden));
    assert(!habit_garden_advance_month(garden, 20280331, &harvest));
}

void exercise_collection()
{
    HabitGardenState garden;
    for (uint32_t year = 2020; year <= 2029; ++year) {
        for (uint32_t month = 1; month <= 12; ++month) {
            HabitGardenHarvest harvest;
            const uint32_t first = year * 10000 + month * 100 + 1;
            habit_garden_advance_month(garden, first, &harvest);
            if (year != 2020 || month != 1) {
                assert(habit_garden_valid_harvest(harvest));
                assert(harvest.count == 1 && garden.count == 0);
            }
            assert(habit_garden_plant(garden, "Monthly", 1, HabitGardenPlant::Rose));
            assert(habit_garden_check_in(garden, 0, first) == HabitGardenCheckIn::Recorded);
        }
    }
    assert(habit_garden_advance_month(garden, 20300101));
    assert(garden.bouquet_count == 104);
    assert(garden.bouquets.front().month == 202912);
    assert(garden.bouquets.back().month == 202105);
    assert(habit_garden_valid(garden));
}
}

int main()
{
    exercise_capacity();
    exercise_saved_garden_upgrade<HabitGardenRecordV1>();
    exercise_saved_garden_upgrade<HabitGardenRecordV2>();
    exercise_editing_and_harvest();
    exercise_collection();
}
