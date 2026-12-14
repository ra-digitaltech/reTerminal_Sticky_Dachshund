#pragma once

#include "habit_garden_state.h"

bool habit_garden_archive_store(const HabitGardenHarvest &harvest);
bool habit_garden_archive_load(const HabitGardenBouquet &bouquet, HabitGardenHarvest &harvest);
void habit_garden_archive_remove(uint32_t month);
