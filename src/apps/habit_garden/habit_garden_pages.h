#pragma once

#include "habit_garden_state.h"

class Canvas;

constexpr size_t kHabitGardenHabitsPerPage = 5;

enum class HabitGardenPage { Today, Garden, Bouquets, Add, Edit, ConfirmDelete, Achievements, TestBouquet, TestAchievements, TestCheckIns };
inline bool habit_garden_is_test_page(HabitGardenPage page)
{
    return page == HabitGardenPage::TestBouquet || page == HabitGardenPage::TestAchievements ||
           page == HabitGardenPage::TestCheckIns;
}

enum class HabitGardenAction { None, Save, CheckIn, Delete, OpenBouquet, Redraw };

struct HabitGardenTestRun {
    HabitGardenState garden{};
    HabitGardenHarvest harvest{};
    uint32_t day = 0;
};

struct HabitGardenUi {
    HabitGardenPage page = HabitGardenPage::Today;
    std::array<char, kHabitGardenMaxNameLength + 1> name{};
    uint16_t bloom_days = 7;
    HabitGardenPlant plant = HabitGardenPlant::Sunflower;
    size_t bouquet = 0;
    size_t habit = 0;
    size_t habit_page = 0;
    size_t achievement_page = 0;
    size_t achievement_count = 0;
    bool numbers = false;
    HabitGardenTestRun test{};
};

void habit_garden_render(Canvas &canvas, const HabitGardenState &garden,
                         const HabitGardenUi &ui, uint32_t today, const char *notice,
                         const HabitGardenHarvest *harvest = nullptr);
HabitGardenAction habit_garden_press(HabitGardenUi &ui, const HabitGardenState &garden,
                                     int width, int height, int x, int y);
