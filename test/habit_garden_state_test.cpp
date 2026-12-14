#include <cassert>
#include <cstdio>
#include <string_view>

#include "habit_garden_record.h"
#include "habit_garden_state.h"

namespace {
void exercise_capacity()
{
    HabitGardenState garden;
    for (size_t i = 0; i < 15; ++i) {
        char name[16];
        std::snprintf(name, sizeof(name), "Habit %u", static_cast<unsigned>(i + 1));
        assert(habit_garden_plant(garden, name, 7, HabitGardenPlant::Sunflower));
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

void exercise_saved_garden_upgrade()
{
    HabitGardenRecordV1 previous;
    previous.count = 4;
    for (size_t i = 0; i < previous.habits.size(); ++i) {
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
    assert(habit_garden_check_in(upgraded, 3, 20280229) == HabitGardenCheckIn::AlreadyRecorded);
    assert(habit_garden_plant(upgraded, "Fifth", 10, HabitGardenPlant::Tulip));

    HabitGardenRecord saved{kHabitGardenRecordVersion, upgraded};
    assert(habit_garden_decode_record(&saved, sizeof(saved), upgraded));
    assert(upgraded.count == 5 && upgraded.bouquet_count == 1);
    assert(!habit_garden_decode_record(&saved, sizeof(saved) - 1, upgraded));
    previous.count = 5;
    assert(!habit_garden_decode_record(&previous, sizeof(previous), upgraded));
    assert(upgraded.count == 5 && upgraded.bouquet_count == 1);
}
}

int main()
{
    exercise_capacity();
    exercise_saved_garden_upgrade();
    HabitGardenState garden;
    assert(habit_garden_valid(garden));
    assert(!habit_garden_plant(garden, "   ", 7, HabitGardenPlant::Sunflower));
    assert(!habit_garden_plant(garden, "Read", 0, HabitGardenPlant::Sunflower));
    assert(!habit_garden_plant(garden, "Read", 366, HabitGardenPlant::Sunflower));
    assert(!habit_garden_plant(garden, "Read", 3, HabitGardenPlant::Count));
    assert(habit_garden_plant(garden, "  Read  ", 3, HabitGardenPlant::Rose));
    assert(std::string_view(garden.habits[0].name.data()) == "Read");
    assert(!habit_garden_plant(garden, "Read", 5, HabitGardenPlant::Tulip));
    assert(habit_garden_plant(garden, "Walk", 1, HabitGardenPlant::Tulip));
    assert(habit_garden_plant(garden, "Stretch", 14, HabitGardenPlant::Sunflower));
    assert(habit_garden_plant(garden, "Water", 100, HabitGardenPlant::Sunflower));

    assert(habit_garden_check_in(garden, 4, 20280227) == HabitGardenCheckIn::InvalidHabit);
    assert(habit_garden_check_in(garden, 0, 0) == HabitGardenCheckIn::InvalidDate);
    assert(habit_garden_check_in(garden, 0, 20270229) == HabitGardenCheckIn::InvalidDate);

    auto &rose = garden.habits[0];
    assert(habit_garden_stage(rose) == HabitGardenStage::Seed);
    assert(habit_garden_check_in(garden, 0, 20280225) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_stage(rose) == HabitGardenStage::Sprout);
    assert(habit_garden_check_in(garden, 0, 20280225) == HabitGardenCheckIn::AlreadyRecorded);
    assert(habit_garden_check_in(garden, 0, 20280224) == HabitGardenCheckIn::DateBeforeLastCheckIn);
    assert(habit_garden_check_in(garden, 0, 20280229) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_stage(rose) == HabitGardenStage::LittlePlant);
    assert(habit_garden_check_in(garden, 1, 20280229) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_stage(garden.habits[1]) == HabitGardenStage::Bloom);
    assert(garden.current.month == 202802 && garden.current.total() == 3);

    assert(habit_garden_check_in(garden, 0, 20280303) == HabitGardenCheckIn::Recorded);
    assert(rose.completed_days == 3 && habit_garden_stage(rose) == HabitGardenStage::Bloom);
    assert(garden.current.total() == 1 && garden.bouquet_count == 1);
    assert(garden.bouquets[0].month == 202802 && garden.bouquets[0].total() == 3);
    assert((garden.bouquets[0].stems == std::array<uint16_t, 3>{0, 2, 1}));
    assert(!habit_garden_advance_month(garden, 20280331));
    assert(!habit_garden_advance_month(garden, 20280229));
    assert(habit_garden_check_in(garden, 2, 20280229) == HabitGardenCheckIn::DateBeforeLastCheckIn);

    assert(habit_garden_advance_month(garden, 20290101));
    assert(garden.bouquet_count == 2 && garden.bouquets[0].month == 202803);
    assert(habit_garden_advance_month(garden, 20290201));
    assert(garden.bouquet_count == 2);
    assert(rose.completed_days == 3);
    assert(habit_garden_valid(garden));
    auto damaged = garden;
    damaged.bouquets[1].month = damaged.bouquets[0].month;
    assert(!habit_garden_valid(damaged));

    for (uint32_t year = 2029; year < 2032; ++year) {
        for (uint32_t month = 1; month <= 12; ++month) {
            if (year == 2029 && month < 2) {
                continue;
            }
            assert(habit_garden_check_in(garden, 2, year * 10000 + month * 100 + 1) ==
                   HabitGardenCheckIn::Recorded);
        }
    }
    assert(habit_garden_advance_month(garden, 20320101));
    assert(garden.bouquet_count == kHabitGardenBouquetCapacity);
    assert(garden.bouquets.front().month == 203112);
    assert(garden.bouquets.back().month == 203001);
    assert(habit_garden_valid(garden));
}
