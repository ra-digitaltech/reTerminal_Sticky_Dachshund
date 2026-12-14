#include "habit_garden_state.h"

#include <algorithm>
#include <limits>
#include <numeric>

#include "mood_tracker_state.h"

namespace {
bool valid_name(std::string_view name)
{
    return !name.empty() && name.size() <= kHabitGardenMaxNameLength &&
           name.front() != ' ' && name.back() != ' ' &&
           std::all_of(name.begin(), name.end(), [](char c) { return c >= ' ' && c <= '~'; });
}

bool valid_plant(HabitGardenPlant plant, uint16_t days)
{
    return plant < HabitGardenPlant::Count && days >= 1 && days <= kHabitGardenMaxBloomDays;
}

bool valid_month(const HabitGardenBouquet &bouquet)
{
    return bouquet.month >= 197001U && bouquet.month <= 999912U &&
           mood_tracker_is_valid_date(bouquet.month * 100U + 1U) &&
           bouquet.total() <= kHabitGardenCapacity * 31U &&
           bouquet.achieved <= kHabitGardenCapacity;
}

bool valid_habit(const HabitGardenHabit &habit, uint32_t month)
{
    const auto end = std::find(habit.name.begin(), habit.name.end(), '\0');
    const std::string_view name(habit.name.data(), end - habit.name.begin());
    return end != habit.name.end() && valid_name(name) && valid_plant(habit.plant, habit.bloom_days) &&
           (habit.completed_days == 0 ? habit.last_completed_day == 0 :
                mood_tracker_is_valid_date(habit.last_completed_day) &&
                habit.last_completed_day / 100U <= month);
}

bool set_habit(HabitGardenState &garden, size_t index, std::string_view name,
               uint16_t bloom_days, HabitGardenPlant plant)
{
    const size_t first = name.find_first_not_of(' ');
    if (first == std::string_view::npos || !valid_plant(plant, bloom_days)) {
        return false;
    }
    name = name.substr(first, name.find_last_not_of(' ') - first + 1);
    if (!valid_name(name)) {
        return false;
    }
    for (size_t i = 0; i < garden.count; ++i) {
        if (i != index && name == garden.habits[i].name.data()) {
            return false;
        }
    }

    std::array<char, kHabitGardenMaxNameLength + 1> saved_name{};
    std::copy(name.begin(), name.end(), saved_name.begin());
    auto &habit = garden.habits[index];
    habit.name = saved_name;
    habit.bloom_days = bloom_days;
    habit.plant = plant;
    return true;
}

}

unsigned HabitGardenBouquet::total() const
{
    return std::accumulate(stems.begin(), stems.end(), 0U);
}

bool habit_garden_plant(HabitGardenState &garden, std::string_view name,
                       uint16_t bloom_days, HabitGardenPlant plant)
{
    if (garden.count >= garden.habits.size() ||
        !set_habit(garden, garden.count, name, bloom_days, plant)) {
        return false;
    }
    ++garden.count;
    return true;
}

bool habit_garden_edit(HabitGardenState &garden, size_t index, std::string_view name,
                      uint16_t bloom_days, HabitGardenPlant plant)
{
    return index < garden.count && set_habit(garden, index, name, bloom_days, plant);
}

bool habit_garden_delete(HabitGardenState &garden, size_t index)
{
    if (index >= garden.count) {
        return false;
    }
    auto at = garden.habits.begin() + index;
    std::move(at + 1, garden.habits.begin() + garden.count, at);
    garden.habits[--garden.count] = {};
    return true;
}

bool habit_garden_complete(const HabitGardenHabit &habit)
{
    return habit.completed_days >= habit.bloom_days;
}

bool habit_garden_advance_month(HabitGardenState &garden, uint32_t day_key,
                               HabitGardenHarvest *harvest)
{
    if (!mood_tracker_is_valid_date(day_key) || day_key / 100U <= garden.current.month) {
        return false;
    }

    // Keep active plants, and capture finished plants before removing them from the garden.
    size_t kept = 0;
    unsigned achieved = 0;
    if (harvest) {
        *harvest = {};
        harvest->month = garden.current.month;
    }
    for (size_t i = 0; i < garden.count; ++i) {
        if (habit_garden_complete(garden.habits[i])) {
            if (harvest) {
                harvest->habits[achieved] = garden.habits[i];
            }
            ++achieved;
        } else {
            garden.habits[kept++] = garden.habits[i];
        }
    }
    std::fill(garden.habits.begin() + kept, garden.habits.begin() + garden.count,
              HabitGardenHabit{});
    garden.count = static_cast<uint8_t>(kept);
    if (harvest) {
        harvest->count = static_cast<uint8_t>(achieved);
    }
    if (garden.current.total() == 0 && harvest) {
        for (size_t i = 0; i < achieved; ++i) {
            ++garden.current.stems[static_cast<size_t>(harvest->habits[i].plant)];
        }
    }
    if (garden.current.total() != 0 || achieved != 0) {
        garden.current.achieved = static_cast<uint8_t>(achieved);
        if (garden.bouquet_count < garden.bouquets.size()) {
            ++garden.bouquet_count;
        }
        std::move_backward(garden.bouquets.begin(),
                           garden.bouquets.begin() + garden.bouquet_count - 1,
                           garden.bouquets.begin() + garden.bouquet_count);
        garden.bouquets[0] = garden.current;
    }

    garden.current = {};
    garden.current.month = day_key / 100U;
    return true;
}

HabitGardenCheckIn habit_garden_check_in(HabitGardenState &garden, size_t index,
                                        uint32_t day_key, HabitGardenHarvest *harvest)
{
    if (index >= garden.count || index >= garden.habits.size()) {
        return HabitGardenCheckIn::InvalidHabit;
    }
    if (!mood_tracker_is_valid_date(day_key)) {
        return HabitGardenCheckIn::InvalidDate;
    }

    const auto &selected = garden.habits[index];
    if (day_key / 100U < garden.current.month || day_key < selected.last_completed_day) {
        return HabitGardenCheckIn::DateBeforeLastCheckIn;
    }
    if (day_key == selected.last_completed_day) {
        return HabitGardenCheckIn::AlreadyRecorded;
    }
    if (habit_garden_complete(selected)) {
        return HabitGardenCheckIn::AlreadyComplete;
    }

    size_t active_index = index;
    if (day_key / 100U > garden.current.month) {
        for (size_t i = 0; i < index; ++i) {
            active_index -= habit_garden_complete(garden.habits[i]);
        }
        habit_garden_advance_month(garden, day_key, harvest);
    }
    auto &habit = garden.habits[active_index];
    habit.last_completed_day = day_key;
    if (habit.completed_days < std::numeric_limits<uint16_t>::max()) {
        ++habit.completed_days;
    }
    ++garden.current.stems[static_cast<size_t>(habit.plant)];
    return HabitGardenCheckIn::Recorded;
}

HabitGardenStage habit_garden_stage(const HabitGardenHabit &habit)
{
    const unsigned done = habit.completed_days;
    if (!done) {
        return HabitGardenStage::Seed;
    }
    if (done >= 2U * habit.bloom_days) {
        return HabitGardenStage::FullGrowth;
    }
    if (done >= habit.bloom_days) {
        return HabitGardenStage::Bloom;
    }
    return done * 2U >= habit.bloom_days ? HabitGardenStage::LittlePlant : HabitGardenStage::Sprout;
}

bool habit_garden_valid(const HabitGardenState &garden)
{
    if (garden.count > garden.habits.size() || garden.bouquet_count > garden.bouquets.size() ||
        (garden.current.month ? !valid_month(garden.current)
                              : garden.current.total() != 0 || garden.bouquet_count != 0)) {
        return false;
    }

    for (size_t i = 0; i < garden.count; ++i) {
        if (!valid_habit(garden.habits[i], garden.current.month)) {
            return false;
        }
    }

    uint32_t previous = garden.current.month;
    for (size_t i = 0; i < garden.bouquet_count; ++i) {
        const auto &bouquet = garden.bouquets[i];
        if (!valid_month(bouquet) || (bouquet.total() == 0 && !bouquet.achieved) || bouquet.month >= previous) {
            return false;
        }
        previous = bouquet.month;
    }
    return true;
}

bool habit_garden_valid_harvest(const HabitGardenHarvest &harvest)
{
    if (!valid_month({harvest.month, {}, harvest.count}) || !harvest.count) {
        return false;
    }
    for (size_t i = 0; i < harvest.count; ++i) {
        if (!valid_habit(harvest.habits[i], harvest.month) || !habit_garden_complete(harvest.habits[i])) {
            return false;
        }
    }
    return true;
}
