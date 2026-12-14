#include <cassert>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "canvas.h"
#include "habit_garden_pages.h"

namespace {
void preview(Canvas &canvas, const char *path)
{
    std::ofstream out(path, std::ios::binary);
    out << "P5\n" << canvas.width() << ' ' << canvas.height() << "\n255\n";
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            out.put(static_cast<char>(static_cast<unsigned>(canvas.pixel_at(x, y)) * 85U));
        }
    }
    assert(out.good());
}

void exercise(Canvas &canvas)
{
    HabitGardenState garden;
    HabitGardenUi ui;
    const auto tap = [&](int x, int y) {
        return habit_garden_press(ui, garden, canvas.width(), canvas.height(), x, y);
    };
    assert(tap(40, canvas.height() - 50) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::Add);
    const bool portrait = canvas.height() > canvas.width();
    const int toolbar_y = portrait ? 285 : 250;
    const int days_y = portrait ? 355 : 315;
    const int plants_y = portrait ? 430 : 378;
    const int actions_y = portrait ? 486 : 428;
    const int middle = canvas.width() / 2;

    assert(tap(14, 104) == HabitGardenAction::Redraw);
    assert(std::string(ui.name.data()) == "Q");
    assert(tap(middle, toolbar_y) == HabitGardenAction::Redraw);
    assert(tap(25, toolbar_y) == HabitGardenAction::Redraw && ui.numbers);
    assert(tap(14, 104) == HabitGardenAction::Redraw);
    assert(std::string(ui.name.data()) == "Q 1");
    assert(tap(canvas.width() - 15, toolbar_y) == HabitGardenAction::Redraw);
    assert(std::string(ui.name.data()) == "Q ");
    assert(tap(middle - 20, toolbar_y) == HabitGardenAction::Redraw);
    assert(tap(canvas.width() - 16, 104) == HabitGardenAction::Redraw);
    assert(std::string(ui.name.data()) == "Q  0");
    assert(tap(middle + canvas.width() / 5, days_y) == HabitGardenAction::Redraw &&
           ui.bloom_days == 8);
    assert(tap(middle, plants_y) == HabitGardenAction::Redraw &&
           ui.plant == HabitGardenPlant::Rose);
    assert(tap(canvas.width() - 15, actions_y) == HabitGardenAction::Save);
    assert(habit_garden_plant(garden, ui.name.data(), ui.bloom_days, ui.plant));
    assert(std::string(garden.habits[0].name.data()) == "Q  0");

    ui.page = HabitGardenPage::Today;
    assert(tap(canvas.width() - 70, 145) == HabitGardenAction::CheckIn && ui.habit == 0);
    assert(tap(40, 145) == HabitGardenAction::CheckIn && ui.habit == 0);
    assert(tap(40, portrait ? 244 : 194) == HabitGardenAction::None);
    assert(habit_garden_plant(garden, "Second", 10, HabitGardenPlant::Sunflower));
    assert(habit_garden_plant(garden, "Third", 4, HabitGardenPlant::Tulip));
    assert(habit_garden_plant(garden, "Fourth", 7, HabitGardenPlant::Rose));
    const int fourth_y = portrait ? 520 : 370;
    assert(tap(40, fourth_y) == HabitGardenAction::CheckIn && ui.habit == 3);
    assert(tap(40, canvas.height() - 50) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::Add);
    ui.page = HabitGardenPage::Today;
    assert(tap(canvas.width() / 2, 70) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::Garden);
    assert(tap(40, fourth_y) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::Edit);
    assert(std::string(ui.name.data()) == "Fourth");
    assert(tap(canvas.width() / 2, actions_y) == HabitGardenAction::Redraw &&
           ui.page == HabitGardenPage::ConfirmDelete);
    assert(tap(60, 200) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Edit);
    assert(tap(canvas.width() - 25, actions_y) == HabitGardenAction::Save);
    assert(tap(canvas.width() / 2, actions_y) == HabitGardenAction::Redraw);
    assert(tap(canvas.width() - 25, 200) == HabitGardenAction::Delete);
    assert(habit_garden_delete(garden, ui.habit));
    ui.page = HabitGardenPage::Garden;
    assert(tap(canvas.width() - 75, 70) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::Bouquets);
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    HabitGardenState single;
    assert(habit_garden_plant(single, "Bloom now", 1, HabitGardenPlant::Rose));
    assert(habit_garden_check_in(single, 0, 20261214) == HabitGardenCheckIn::Recorded);
    ui.page = HabitGardenPage::Today;
    assert(habit_garden_press(ui, single, canvas.width(), canvas.height(), 45, 145) == HabitGardenAction::None);
    ui.page = HabitGardenPage::Garden;
    assert(habit_garden_press(ui, single, canvas.width(), canvas.height(), 45, 145) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::Edit);
}

void exercise_bouquet_test(Canvas &canvas)
{
    HabitGardenState garden{};
    HabitGardenUi ui{};
    ui.page = HabitGardenPage::Bouquets;
    const auto tap = [&](int x, int y) {
        return habit_garden_press(ui, garden, canvas.width(), canvas.height(), x, y);
    };
    const int center = canvas.width() / 2;
    const int bottom = canvas.height() - 48;
    assert(tap(center, bottom) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::TestBouquet && habit_garden_is_test_page(ui.page));
    habit_garden_render(canvas, garden, ui, 0, nullptr);
    unsigned ink = 0;
    for (int y = 210; y < 300; ++y) {
        for (int x = center - 60; x < center + 60; ++x) {
            ink += canvas.pixel_at(x, y) != GrayLevel::White;
        }
    }
    assert(ink > 300);
    if (canvas.height() > canvas.width()) {
        preview(canvas, "/tmp/sticky-habit-bouquet-test-preview.pgm");
    }
    assert(tap(center, 250) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::TestAchievements && habit_garden_is_test_page(ui.page));
    habit_garden_render(canvas, garden, ui, 0, nullptr);
    assert(tap(center, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::TestBouquet);
    assert(tap(40, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Bouquets);
    assert(garden.current.month == 0 && garden.bouquet_count == 0 && garden.count == 0);

    assert(habit_garden_plant(garden, "My real habit", 14, HabitGardenPlant::Rose));
    assert(habit_garden_check_in(garden, 0, 20261003) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_advance_month(garden, 20261101));
    assert(habit_garden_check_in(garden, 0, 20261105) == HabitGardenCheckIn::Recorded);
    assert(habit_garden_advance_month(garden, 20261201));
    ui.bouquet = 1;
    assert(tap(center + 50, bottom) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::TestBouquet);
    assert(tap(canvas.width() - 40, bottom) == HabitGardenAction::Redraw);
    assert(ui.page == HabitGardenPage::TestAchievements);
    assert(tap(center, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::TestBouquet);
    assert(tap(center, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::TestCheckIns);
    assert(habit_garden_is_test_page(ui.page) && ui.test.garden.count == 3);
    const int harvest_button = canvas.width() - 70;
    assert(tap(harvest_button, bottom) == HabitGardenAction::None);
    assert(tap(50, 150) == HabitGardenAction::Redraw);
    assert(tap(50, 150) == HabitGardenAction::None);
    assert(tap(50, 220) == HabitGardenAction::Redraw);
    assert(tap(center, bottom) == HabitGardenAction::Redraw && ui.test.day == 20261102);
    assert(tap(50, 220) == HabitGardenAction::Redraw);
    assert(tap(harvest_button, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::TestBouquet);
    assert(ui.test.garden.bouquets[0].total() == 3);
    assert((ui.test.garden.bouquets[0].stems == std::array<uint16_t, 3>{2, 1, 0}));
    assert(ui.test.harvest.count == 2 && ui.test.garden.count == 1);
    assert(std::string(ui.test.harvest.habits[0].name.data()) == "Read");
    assert(std::string(ui.test.harvest.habits[1].name.data()) == "Walk");
    assert(std::string(ui.test.garden.habits[0].name.data()) == "Stretch");
    habit_garden_render(canvas, garden, ui, 0, nullptr);
    if (canvas.height() > canvas.width()) {
        preview(canvas, "/tmp/sticky-habit-simulated-harvest.pgm");
    }
    assert(tap(harvest_button, bottom) == HabitGardenAction::Redraw &&
           ui.page == HabitGardenPage::TestAchievements);
    assert(tap(center, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::TestBouquet);
    assert(tap(center, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::TestCheckIns);
    assert(ui.test.garden.current.total() == 0 && ui.test.harvest.count == 0);
    assert(tap(40, bottom) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Bouquets);
    assert(ui.bouquet == 1 && garden.bouquet_count == 2 && garden.count == 1);
    assert(garden.current.month == 202612 && garden.current.total() == 0);
    assert(garden.habits[0].completed_days == 2 && garden.habits[0].last_completed_day == 20261105);
    assert(garden.bouquets[0].month == 202611 && garden.bouquets[1].month == 202610);
}


void exercise_pagination(Canvas &canvas)
{
    HabitGardenState garden;
    HabitGardenUi ui;
    const auto tap = [&](int x, int y) {
        return habit_garden_press(ui, garden, canvas.width(), canvas.height(), x, y);
    };
    const int left_arrow = 45;
    const int center = canvas.width() / 2;
    const int right_arrow = canvas.width() - 45;
    const int footer = canvas.height() - 45;
    const int fifth = canvas.height() > canvas.width() ? 630 : 375;

    for (unsigned i = 1; i <= 5; ++i) {
        char name[16];
        std::snprintf(name, sizeof(name), "Habit %u", i);
        assert(habit_garden_plant(garden, name, 7, HabitGardenPlant::Rose));
    }
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    assert(tap(left_arrow, fifth) == HabitGardenAction::CheckIn && ui.habit == 4);
    assert(tap(right_arrow, footer) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Add);
    ui.page = HabitGardenPage::Today;
    assert(habit_garden_plant(garden, "Sixth", 7, HabitGardenPlant::Tulip));
    assert(tap(left_arrow, footer) == HabitGardenAction::None);
    assert(tap(right_arrow, footer) == HabitGardenAction::Redraw && ui.habit_page == 1);
    assert(tap(left_arrow, 150) == HabitGardenAction::CheckIn && ui.habit == 5);
    assert(tap(left_arrow, fifth) == HabitGardenAction::None);
    assert(tap(right_arrow, footer) == HabitGardenAction::None);
    assert(tap(center, 75) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Garden);
    assert(ui.habit_page == 1);
    assert(tap(left_arrow, 150) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Edit);
    assert(ui.habit == 5 && std::string(ui.name.data()) == "Sixth");
    ui.page = HabitGardenPage::Garden;
    assert(tap(left_arrow, footer) == HabitGardenAction::Redraw && ui.habit_page == 0);

    for (unsigned i = 7; i <= 15; ++i) {
        char name[16];
        std::snprintf(name, sizeof(name), "Habit %u", i);
        assert(habit_garden_plant(garden, name, 7, HabitGardenPlant::Sunflower));
    }
    assert(tap(center, footer) == HabitGardenAction::None);
    assert(tap(right_arrow, footer) == HabitGardenAction::Redraw);
    assert(tap(right_arrow, footer) == HabitGardenAction::Redraw && ui.habit_page == 2);
    assert(tap(right_arrow, footer) == HabitGardenAction::None);
    assert(tap(left_arrow, 75) == HabitGardenAction::Redraw && ui.page == HabitGardenPage::Today);
    assert(tap(left_arrow, fifth) == HabitGardenAction::CheckIn && ui.habit == 14);
    assert(tap(left_arrow, footer) == HabitGardenAction::Redraw && ui.habit_page == 1);
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, canvas.height() > canvas.width() ? "/tmp/sticky-habit-paged-portrait.pgm"
                                                     : "/tmp/sticky-habit-paged-landscape.pgm");
}
}

int main()
{
    std::vector<uint8_t> pixels(480 * 800 / 4);
    Canvas canvas(800, 480, pixels.data(), pixels.size());
    exercise(canvas);
    exercise_pagination(canvas);
    exercise_bouquet_test(canvas);
    canvas.set_rotation(CanvasRotation::Deg90Clockwise);
    exercise(canvas);
    exercise_pagination(canvas);
    exercise_bouquet_test(canvas);

    HabitGardenState garden;
    HabitGardenUi ui;
    assert(habit_garden_plant(garden, "READ", 7, HabitGardenPlant::Rose));
    assert(habit_garden_plant(garden, "WALK", 6, HabitGardenPlant::Sunflower));
    assert(habit_garden_plant(garden, "STRETCH", 20, HabitGardenPlant::Tulip));
    assert(habit_garden_plant(garden, "TAKE A MORNING WALK", 14, HabitGardenPlant::Sunflower));
    for (uint32_t day = 20261118; day <= 20261130; ++day) {
        if (!habit_garden_complete(garden.habits[0])) {
            assert(habit_garden_check_in(garden, 0, day) == HabitGardenCheckIn::Recorded);
        }
        if (day % 2 == 0 && !habit_garden_complete(garden.habits[1])) {
            assert(habit_garden_check_in(garden, 1, day) == HabitGardenCheckIn::Recorded);
        }
        if (day % 3 == 0) {
            assert(habit_garden_check_in(garden, 2, day) == HabitGardenCheckIn::Recorded);
        }
    }
    HabitGardenHarvest harvest;
    assert(habit_garden_advance_month(garden, 20261201, &harvest));
    assert(harvest.count == 2 && garden.count == 2);
    assert(habit_garden_check_in(garden, 0, 20261214) == HabitGardenCheckIn::Recorded);
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-today.pgm");
    ui.page = HabitGardenPage::Garden;
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-garden.pgm");
    canvas.set_rotation(CanvasRotation::Deg0);
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-garden-landscape.pgm");
    ui.page = HabitGardenPage::Today;
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-today-landscape.pgm");
    canvas.set_rotation(CanvasRotation::Deg90Clockwise);
    ui.page = HabitGardenPage::Bouquets;
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-bouquets.pgm");
    assert(habit_garden_press(ui, garden, canvas.width(), canvas.height(), 240, 260) ==
           HabitGardenAction::OpenBouquet);
    ui.page = HabitGardenPage::Achievements;
    habit_garden_render(canvas, garden, ui, 20261214, nullptr, &harvest);
    preview(canvas, "/tmp/sticky-habit-achievements.pgm");
    assert(habit_garden_press(ui, garden, canvas.width(), canvas.height(), 240, 750) ==
           HabitGardenAction::Redraw && ui.page == HabitGardenPage::Bouquets);
    canvas.set_rotation(CanvasRotation::Deg0);
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    assert(canvas.pixel_at(400, 20) == GrayLevel::White);
    // Artwork stays clear of the divider and the navigation area.
    assert(canvas.pixel_at(400, 360) == GrayLevel::White);
    assert(canvas.pixel_at(400, 423) == GrayLevel::White);
    preview(canvas, "/tmp/sticky-habit-bouquets-landscape.pgm");
    canvas.set_rotation(CanvasRotation::Deg90Clockwise);
    ui.page = HabitGardenPage::Add;
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-add.pgm");
    canvas.set_rotation(CanvasRotation::Deg0);
    habit_garden_render(canvas, garden, ui, 20261214, nullptr);
    preview(canvas, "/tmp/sticky-habit-add-landscape.pgm");
}
