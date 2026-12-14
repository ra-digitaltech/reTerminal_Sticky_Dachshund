#include "habit_garden_pages.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "canvas.h"

namespace {
constexpr int kMargin = 20;
constexpr int kTabsY = 52;
constexpr int kTabsHeight = 44;
constexpr int kRowY = 126;
constexpr int kCardGap = 6;
constexpr int kAddHabitHeight = 46;

constexpr int kPageArrowWidth = 62;
constexpr int kPageArrowGap = 8;

struct HabitListLayout {
    size_t pages;
    size_t page;
    size_t first;
    size_t end;
    int row_height;
    int footer_y;
    int add_left;
    int add_right;

    HabitListLayout(int width, int height, size_t count, size_t requested_page)
        : pages(std::max<size_t>(1, (count + kHabitGardenHabitsPerPage - 1) / kHabitGardenHabitsPerPage)),
          page(std::min(requested_page, pages - 1)),
          first(page * kHabitGardenHabitsPerPage),
          end(std::min(first + kHabitGardenHabitsPerPage, count)),
          row_height(height > width ? 120 : count >= kHabitGardenHabitsPerPage ? 56 : 70),
          footer_y(height - 68),
          add_left(kMargin + (pages > 1 ? kPageArrowWidth + kPageArrowGap : 0)),
          add_right(width - add_left) {}
};

constexpr int kFormMargin = 12;
constexpr int kKeyY = 96;
constexpr int kKeyColumns = 10;
constexpr int kKeyRows = 3;
constexpr char kLetters[] = "QWERTYUIOP" "ASDFGHJKL'" "ZXCVBNM-.,";
constexpr char kNumbers[] = "1234567890" "!@#$%&*()+" "-=/.,:?_'\"";
static_assert(sizeof(kLetters) == kKeyRows * kKeyColumns + 1);
static_assert(sizeof(kNumbers) == sizeof(kLetters));

struct AddLayout {
    int width;
    int key_height;
    int control_height;

    AddLayout(int screen_width, int screen_height)
        : width(screen_width - 2 * kFormMargin),
          key_height(screen_height > screen_width ? 55 : 44),
          control_height(screen_height > screen_width ? 49 : 42) {}

    int toolbar() const { return kKeyY + kKeyRows * key_height; }
    int days() const { return toolbar() + control_height + 23; }
    int plants() const { return days() + control_height + 23; }
    int actions() const { return plants() + control_height + 8; }

    int edge(int index, int columns) const { return kFormMargin + index * width / columns; }
    int column(int x, int columns) const
    {
        // Use the same rounded edges as rendering on either orientation.
        return ((x - kFormMargin + 1) * columns - 1) / width;
    }
};

constexpr const char *kPlants[] = {"Sunflower", "Rose", "Tulip"};
constexpr auto kBlack = GrayLevel::Black;
constexpr auto kWhite = GrayLevel::White;
constexpr auto kGray = GrayLevel::DarkGray;
constexpr auto kLight = GrayLevel::LightGray;

void button(Canvas &c, int x, int y, int width, int height, const char *text, bool active = false)
{
    if (active) {
        c.fill_rect(x, y, width, height, kBlack);
    } else {
        c.draw_rect(x, y, width, height);
    }
    const int text_width = static_cast<int>(std::strlen(text)) * 12;
    c.draw_text(x + (width - text_width) / 2, y + (height - 14) / 2, text, 2,
                active ? kWhite : kBlack);
}

void habit_page_arrow(Canvas &canvas, int x, int y, bool forward)
{
    canvas.draw_rect(x, y, kPageArrowWidth, kAddHabitHeight);
    const int center_x = x + kPageArrowWidth / 2;
    const int center_y = y + kAddHabitHeight / 2;
    const int direction = forward ? 1 : -1;
    const int tip_x = center_x + 9 * direction;
    for (int offset = -1; offset <= 1; ++offset) {
        canvas.draw_line(center_x - 10 * direction, center_y + offset, tip_x, center_y + offset);
        canvas.draw_line(tip_x, center_y + offset, tip_x - 8 * direction, center_y - 8 + offset);
        canvas.draw_line(tip_x, center_y + offset, tip_x - 8 * direction, center_y + 8 + offset);
    }
}

void flower(Canvas &c, int x, int y, HabitGardenPlant plant, int scale)
{
    switch (plant) {
    case HabitGardenPlant::Sunflower:
        c.fill_circle(x, y - 6 * scale, 4 * scale);
        c.fill_circle(x - 6 * scale, y, 4 * scale);
        c.fill_circle(x + 6 * scale, y, 4 * scale);
        c.fill_circle(x, y + 6 * scale, 4 * scale);
        c.fill_circle(x, y, 6 * scale);
        c.fill_circle(x, y, 3 * scale, kWhite);
        break;
    case HabitGardenPlant::Rose:
        c.fill_circle(x, y, 9 * scale);
        c.draw_circle(x + scale, y - scale, 5 * scale, kWhite);
        c.draw_line(x - 2 * scale, y + scale, x + 3 * scale, y - 3 * scale, kWhite);
        break;
    case HabitGardenPlant::Tulip:
        c.fill_circle(x, y + 2 * scale, 8 * scale);
        c.fill_rect(x - 8 * scale, y - 7 * scale, 5 * scale, 9 * scale, kBlack);
        c.fill_rect(x + 4 * scale, y - 7 * scale, 5 * scale, 9 * scale, kBlack);
        c.fill_rect(x - 2 * scale, y - 9 * scale, 5 * scale, 12 * scale, kBlack);
        break;
    case HabitGardenPlant::Count:
        break;
    }
}

void growth(Canvas &c, int x, int y, const HabitGardenHabit &habit, int scale)
{
    const auto stage = habit_garden_stage(habit);
    c.draw_line(x - 15 * scale, y + 17 * scale, x + 15 * scale, y + 17 * scale);
    if (stage == HabitGardenStage::Seed) {
        c.fill_circle(x, y + 9 * scale, 3 * scale);
        return;
    }
    c.fill_rect(x - scale, y - 13 * scale, 3 * scale, 30 * scale, kBlack);
    c.fill_circle(x - 5 * scale, y + 3 * scale, 4 * scale);
    if (stage >= HabitGardenStage::LittlePlant) {
        c.fill_circle(x + 6 * scale, y - 4 * scale, 4 * scale);
    }
    if (stage >= HabitGardenStage::Bloom) {
        flower(c, x, y - 12 * scale, habit.plant, scale);
    }
    if (stage == HabitGardenStage::FullGrowth) {
        c.fill_circle(x + 10 * scale, y + 10 * scale, 4 * scale);
    }
}

void render_add(Canvas &c, const HabitGardenUi &ui)
{
    const AddLayout layout(c.width(), c.height());
    const auto control = [&](int start, int end, int columns, int y, int height,
                             const char *label, bool active = false) {
        const int x = layout.edge(start, columns);
        button(c, x + 2, y + 2, layout.edge(end, columns) - x - 4, height - 4, label, active);
    };
    c.draw_text(kFormMargin, 14, ui.page == HabitGardenPage::Edit ? "Edit habit" : "Plant a habit", 4);
    c.draw_text(kFormMargin, 47, "Name", 2);
    c.draw_rect(kFormMargin, 65, layout.width, 28);
    c.draw_text(kFormMargin + 8, 72, ui.name.data(), 2);

    const char *keys = ui.numbers ? kNumbers : kLetters;
    for (int row = 0; row < kKeyRows; ++row) {
        for (int column = 0; column < kKeyColumns; ++column) {
            const char label[] = {keys[row * kKeyColumns + column], '\0'};
            control(column, column + 1, kKeyColumns, kKeyY + row * layout.key_height,
                    layout.key_height, label);
        }
    }
    control(0, 2, 10, layout.toolbar(), layout.control_height, ui.numbers ? "ABC" : "123");
    control(2, 8, 10, layout.toolbar(), layout.control_height, "Space");
    control(8, 10, 10, layout.toolbar(), layout.control_height, "Delete");

    c.draw_text(kFormMargin, layout.days() - 17, "Completed days to bloom", 2);
    char days[8];
    std::snprintf(days, sizeof(days), "%u", static_cast<unsigned>(ui.bloom_days));
    const int count_width = static_cast<int>(std::strlen(days)) * 12 - 2;
    c.draw_text((c.width() - count_width) / 2, layout.days() + (layout.control_height - 14) / 2, days, 2);
    control(0, 1, 5, layout.days(), layout.control_height, "-10");
    control(1, 2, 5, layout.days(), layout.control_height, "-1");
    control(3, 4, 5, layout.days(), layout.control_height, "+1");
    control(4, 5, 5, layout.days(), layout.control_height, "+10");

    c.draw_text(kFormMargin, layout.plants() - 17, "What will bloom?", 2);
    for (int i = 0; i < 3; ++i) {
        control(i, i + 1, 3, layout.plants(), layout.control_height, kPlants[i],
                static_cast<int>(ui.plant) == i);
    }
    const bool editing = ui.page == HabitGardenPage::Edit;
    const int columns = editing ? 3 : 2;
    control(0, 1, columns, layout.actions(), layout.control_height, "Cancel");
    if (editing) {
        control(1, 2, columns, layout.actions(), layout.control_height, "Delete habit");
    }
    control(columns - 1, columns, columns, layout.actions(), layout.control_height,
            editing ? "Save" : "Plant", true);
}

HabitGardenAction press_add(HabitGardenUi &ui, const AddLayout &layout, int x, int y)
{
    if (x < kFormMargin || x >= kFormMargin + layout.width) {
        return HabitGardenAction::None;
    }
    const auto len = std::strlen(ui.name.data());
    if (y >= kKeyY && y < layout.toolbar()) {
        if (len < kHabitGardenMaxNameLength) {
            const int row = (y - kKeyY) / layout.key_height;
            ui.name[len] = (ui.numbers ? kNumbers : kLetters)[row * kKeyColumns + layout.column(x, kKeyColumns)];
        }
    } else if (y >= layout.toolbar() && y < layout.toolbar() + layout.control_height) {
        const int column = layout.column(x, 10);
        if (column < 2) {
            ui.numbers = !ui.numbers;
        } else if (column >= 8) {
            if (len > 0) {
                ui.name[len - 1] = '\0';
            }
        } else if (len < kHabitGardenMaxNameLength) {
            ui.name[len] = ' ';
        }
    } else if (y >= layout.days() && y < layout.days() + layout.control_height) {
        constexpr int adjustments[] = {-10, -1, 0, 1, 10};
        const int delta = adjustments[layout.column(x, 5)];
        if (delta == 0) {
            return HabitGardenAction::None;
        }
        ui.bloom_days = static_cast<uint16_t>(std::clamp<int>(ui.bloom_days + delta, 1, kHabitGardenMaxBloomDays));
    } else if (y >= layout.plants() && y < layout.plants() + layout.control_height) {
        ui.plant = static_cast<HabitGardenPlant>(layout.column(x, 3));
    } else if (y >= layout.actions() && y < layout.actions() + layout.control_height) {
        const bool editing = ui.page == HabitGardenPage::Edit;
        const int columns = editing ? 3 : 2;
        const int action = layout.column(x, columns);
        if (action == columns - 1) {
            return HabitGardenAction::Save;
        }
        ui.page = editing ? (action == 1 ? HabitGardenPage::ConfirmDelete : HabitGardenPage::Garden)
                          : HabitGardenPage::Today;
    } else {
        return HabitGardenAction::None;
    }
    return HabitGardenAction::Redraw;
}

struct BouquetPoint {
    int x;
    int y;
};

class BouquetArt {
public:
    BouquetArt(Canvas &canvas, int top, int scale)
        : canvas_(canvas), top_(top), scale_(scale) {}

    void line(BouquetPoint start, BouquetPoint end, GrayLevel ink = kBlack)
    {
        canvas_.draw_line(x(start.x), y(start.y), x(end.x), y(end.y), ink);
    }

    void disc(BouquetPoint center, int radius, GrayLevel ink)
    {
        canvas_.fill_circle(x(center.x), y(center.y), radius * scale_ / 100, ink);
    }

    // Round each corner in screen coordinates before filling and outlining the shape.
    template <size_t Corners>
    void shape(const BouquetPoint (&vertices)[Corners], GrayLevel ink, int trim = 27)
    {
        constexpr int subdivisions = 4;
        constexpr int divisor = subdivisions * subdivisions;
        std::array<BouquetPoint, Corners * (subdivisions + 1)> outline{};
        size_t used = 0;
        for (size_t i = 0; i < Corners; ++i) {
            const auto corner = vertices[i];
            const BouquetPoint center{x(corner.x), y(corner.y)};
            const auto inset = [&](BouquetPoint neighbor) {
                return BouquetPoint{center.x + (x(neighbor.x) - center.x) * trim / 100,
                                    center.y + (y(neighbor.y) - center.y) * trim / 100};
            };
            const auto start = inset(vertices[(i + Corners - 1) % Corners]);
            const auto end = inset(vertices[(i + 1) % Corners]);
            for (int step = 0; step <= subdivisions; ++step) {
                const int rest = subdivisions - step;
                const int a = rest * rest;
                const int b = 2 * rest * step;
                const int c = step * step;
                outline[used++] = {(start.x * a + center.x * b + end.x * c + divisor / 2) / divisor,
                                   (start.y * a + center.y * b + end.y * c + divisor / 2) / divisor};
            }
        }

        int top = outline.front().y;
        int bottom = top;
        for (const auto point : outline) {
            top = std::min(top, point.y);
            bottom = std::max(bottom, point.y);
        }
        for (int row = top; row < bottom; ++row) {
            std::array<int, outline.size()> crossings{};
            size_t count = 0;
            auto start = outline.back();
            for (const auto end : outline) {
                if (row >= std::min(start.y, end.y) && row < std::max(start.y, end.y)) {
                    crossings[count++] = start.x + (row - start.y) * (end.x - start.x) / (end.y - start.y);
                }
                start = end;
            }
            std::sort(crossings.begin(), crossings.begin() + count);
            for (size_t i = 1; i < count; i += 2) {
                canvas_.draw_line(crossings[i - 1], row, crossings[i], row, ink);
            }
        }
        auto start = outline.back();
        for (const auto end : outline) {
            canvas_.draw_line(start.x, start.y, end.x, end.y);
            start = end;
        }
    }

    void stem(BouquetPoint head, int bend)
    {
        auto previous = head;
        for (int step = 1; step <= 64; ++step) {
            const auto point = stem_point(head, bend, step);
            const int radius = (2 + step / 22) * scale_ / 100;
            for (int offset = -radius; offset <= radius; ++offset) {
                canvas_.draw_line(x(previous.x) + offset, y(previous.y),
                                  x(point.x) + offset, y(point.y), kBlack);
            }
            previous = point;
        }
        previous = stem_point(head, bend, 8);
        for (int step = 9; step <= 52; ++step) {
            const auto point = stem_point(head, bend, step);
            line({previous.x - 1, previous.y}, {point.x - 1, point.y}, kGray);
            previous = point;
        }
    }

    static BouquetPoint stem_point(BouquetPoint head, int bend, int step)
    {
        constexpr int whole = 64;
        const int remaining = whole - step;
        const int start = remaining * remaining;
        const int middle = 2 * remaining * step;
        const int end = step * step;
        return {(head.x * start + (head.x * 4 / 5 + bend) * middle) / (whole * whole),
                (head.y * start + 135 * middle + 222 * end) / (whole * whole)};
    }

    void leaf(BouquetPoint base, int dx, int dy, GrayLevel ink)
    {
        const auto point = [=](int length, int side) {
            return BouquetPoint{base.x + (dx * length - dy * side) / 100,
                                base.y + (dy * length + dx * side) / 100};
        };
        shape({base, point(23, 9), point(49, 12), point(71, 10), point(92, 5),
               point(100, 0), point(91, -5), point(69, -11), point(46, -12),
               point(22, -9)}, ink, 46);
        line(point(5, 0), point(48, 2), kGray);
        line(point(48, 2), point(86, 0), kGray);
    }

    void blossom(BouquetPoint head, HabitGardenPlant plant)
    {
        const auto [x, y] = head;
        if (plant == HabitGardenPlant::Sunflower) {
            constexpr BouquetPoint petals[] = {
                {0, -13}, {8, -11}, {13, -4}, {13, 4}, {8, 11},
                {0, 13}, {-8, 11}, {-13, 4}, {-13, -4}, {-8, -11},
            };
            for (const auto p : petals) {
                disc({x + p.x, y + p.y}, 7, kBlack);
                disc({x + p.x, y + p.y}, 5, kWhite);
            }
            disc(head, 11, kBlack);
            disc(head, 8, kGray);
            for (int dy = -4; dy <= 4; dy += 4) {
                disc({x + dy / 2 - 3, y + dy}, 1, kWhite);
                disc({x + dy / 2 + 3, y + dy}, 1, kWhite);
            }
        } else if (plant == HabitGardenPlant::Rose) {
            disc({x - 6, y + 3}, 13, kBlack);
            disc({x + 7, y + 1}, 13, kBlack);
            disc({x, y - 5}, 13, kBlack);
            disc({x - 5, y + 3}, 11, kLight);
            disc({x + 6, y + 2}, 10, kWhite);
            disc({x, y - 5}, 10, kLight);
            disc({x - 2, y - 4}, 7, kBlack);
            disc({x - 1, y - 5}, 5, kWhite);
            disc({x + 1, y - 5}, 2, kGray);
            line({x - 12, y + 4}, {x - 4, y + 8}, kGray);
            line({x - 4, y + 8}, {x + 6, y + 6}, kGray);
        } else {
            shape({{x - 15, y - 13}, {x - 5, y - 7}, {x, y - 17},
                   {x + 7, y - 7}, {x + 15, y - 13}, {x + 13, y + 5},
                   {x + 6, y + 13}, {x - 6, y + 13}, {x - 13, y + 5}}, kLight);
            shape({{x - 14, y - 11}, {x - 4, y - 5}, {x + 2, y + 2},
                   {x + 7, y + 12}, {x - 6, y + 13}, {x - 13, y + 5}}, kGray);
            line({x + 12, y - 8}, {x + 4, y + 4}, kWhite);
        }
    }

    void wrapping_back()
    {
        // The stems are drawn over this inner pocket and under the front lip.
        shape({{-97, 118}, {-78, 99}, {-44, 91}, {0, 94}, {43, 89},
               {77, 97}, {96, 115}, {75, 151}, {0, 172}, {-75, 151}}, kWhite, 39);
        shape({{-92, 119}, {-66, 107}, {-30, 104}, {0, 106}, {40, 102},
               {70, 105}, {92, 116}, {75, 150}, {0, 167}, {-75, 150}}, kLight, 40);
    }

    void wrapping_front()
    {
        shape({{-97, 118}, {-75, 133}, {-40, 145}, {0, 154}, {38, 144},
               {71, 130}, {96, 115}, {65, 171}, {22, 234}, {36, 254},
               {-24, 268}, {-25, 234}, {-67, 167}}, kWhite, 32);
        shape({{-94, 121}, {-72, 136}, {-38, 148}, {0, 155},
               {-20, 169}, {-49, 160}, {-67, 150}}, kLight, 39);
        shape({{91, 120}, {65, 135}, {37, 146}, {0, 155},
               {-20, 169}, {31, 159}, {61, 147}}, kLight, 39);
        line({-73, 147}, {-34, 206}, kGray);
        line({70, 146}, {25, 201}, kGray);
        line({-57, 178}, {-38, 200}, kLight);
        line({62, 155}, {33, 188}, kLight);
        line({-15, 244}, {-12, 258}, kGray);
        line({9, 244}, {16, 253}, kGray);

        shape({{-4, 225}, {-16, 240}, {-44, 260}, {-36, 244}, {-47, 242},
               {-23, 229}}, kLight);
        shape({{2, 226}, {20, 236}, {40, 260}, {24, 254}, {21, 264}, {11, 243}}, kWhite);
        shape({{-3, 226}, {-24, 210}, {-42, 209}, {-46, 218}, {-42, 228},
               {-25, 234}, {-7, 232}}, kWhite, 44);
        shape({{3, 226}, {22, 211}, {41, 207}, {47, 215}, {43, 227},
               {24, 233}, {5, 231}}, kWhite, 44);
        line({-33, 219}, {-10, 227}, kGray);
        line({33, 218}, {10, 226}, kGray);
        disc({0, 226}, 7, kBlack);
        disc({0, 225}, 4, kLight);
    }

private:
    int x(int value) const { return canvas_.width() / 2 + value * scale_ / 100; }
    int y(int value) const { return top_ + value * scale_ / 100; }

    Canvas &canvas_;
    int top_;
    int scale_;
};

void illustration(Canvas &canvas, const HabitGardenBouquet &bouquet, int top, int scale)
{
    constexpr BouquetPoint slots[] = {
        {0, 49}, {-39, 68}, {37, 69}, {-68, 51}, {67, 46}, {6, 14},
        {-30, 21}, {34, 19}, {-88, 85}, {88, 79}, {-76, 15}, {71, 12},
    };
    constexpr size_t capacity = std::size(slots);
    std::array<HabitGardenPlant, capacity> plants{};
    auto remaining = bouquet.stems;
    const unsigned total = bouquet.total();
    const unsigned count = std::min<unsigned>(capacity, total <= 4 ? total : 4 + (total + 5) / 6);

    // Every harvested variety gets a head before filling out the arrangement.
    size_t placed = 0;
    for (size_t type = 0; type < remaining.size() && placed < count; ++type) {
        if (remaining[type]) {
            --remaining[type];
            plants[placed++] = static_cast<HabitGardenPlant>(type);
        }
    }
    while (placed < count) {
        const auto most = std::max_element(remaining.begin(), remaining.end());
        plants[placed++] = static_cast<HabitGardenPlant>(most - remaining.begin());
        --*most;
    }

    BouquetArt art(canvas, top, scale);
    art.wrapping_back();
    for (size_t i = 0; i < count; ++i) {
        const auto head = slots[i];
        art.stem(head, i % 2 == 0 ? 11 : -11);
    }
    for (size_t i = 0; i < count; ++i) {
        const auto head = slots[i];
        const int bend = i % 2 == 0 ? 11 : -11;
        const int side = head.x == 0 ? 1 : (head.x < 0 ? -1 : 1);
        const auto base = BouquetArt::stem_point(head, bend, 16 + 3 * static_cast<int>(i % 3));
        art.leaf(base, side * (21 + static_cast<int>(i % 3) * 4), -19, kWhite);
        if (i < 3) {
            const auto lower = BouquetArt::stem_point(head, bend, 28);
            art.leaf(lower, -side * 22, -15, kLight);
        }
    }
    art.wrapping_front();
    for (size_t i = count; i > 0; --i) {
        art.blossom(slots[i - 1], plants[i - 1]);
    }
}

void centered(Canvas &canvas, int y, const char *text, int scale, GrayLevel ink = kBlack)
{
    const int width = static_cast<int>(std::strlen(text)) * 6 * scale - scale;
    canvas.draw_text((canvas.width() - width) / 2, y, text, scale, ink);
}

void render_achievements(Canvas &c, const HabitGardenBouquet &bouquet,
                         const HabitGardenHarvest *harvest, size_t page)
{
    c.draw_text(kMargin, 111, "Achieved habits", 3);
    char summary[32];
    std::snprintf(summary, sizeof(summary), "%04u-%02u   %u completed",
                  static_cast<unsigned>(bouquet.month / 100U),
                  static_cast<unsigned>(bouquet.month % 100U), static_cast<unsigned>(bouquet.achieved));
    c.draw_text(kMargin, 146, summary, 2, kGray);
    if (!bouquet.achieved) {
        c.draw_text(kMargin, 192, "No completed habits recorded.", 2);
    } else if (harvest && harvest->count) {
        const size_t first = page * kHabitGardenHabitsPerPage;
        const size_t end = std::min(first + kHabitGardenHabitsPerPage, static_cast<size_t>(harvest->count));
        for (size_t i = first; i < end; ++i) {
            const auto &habit = harvest->habits[i];
            const int y = 176 + static_cast<int>(i - first) * 43;
            c.draw_text(kMargin, y, habit.name.data(), 2);
            char description[32];
            std::snprintf(description, sizeof(description), "%s / %u days",
                          kPlants[static_cast<size_t>(habit.plant)], static_cast<unsigned>(habit.completed_days));
            c.draw_text(kMargin, y + 18, description, 2, kGray);
        }
        if (page > 0) {
            habit_page_arrow(c, kMargin, c.height() - 68, false);
        }
        if (end < harvest->count) {
            habit_page_arrow(c, c.width() - kMargin - kPageArrowWidth, c.height() - 68, true);
        }
    }
    button(c, c.width() / 2 - 60, c.height() - 68, 120, kAddHabitHeight, "Back");
}

std::array<size_t, kHabitGardenCapacity> visible_habits(const HabitGardenState &garden,
                                                       HabitGardenPage page, size_t &count)
{
    std::array<size_t, kHabitGardenCapacity> indices{};
    count = 0;
    for (size_t i = 0; i < garden.count; ++i) {
        if (page != HabitGardenPage::Today || !habit_garden_complete(garden.habits[i])) {
            indices[count++] = i;
        }
    }
    return indices;
}

constexpr HabitGardenBouquet kTestBouquet{202611, {8, 7, 5}, 3};

constexpr HabitGardenHarvest kTestHarvest{
    202611,
    {{
        {{"READ"}, HabitGardenPlant::Rose, 7, 7, 20261124},
        {{"WALK"}, HabitGardenPlant::Sunflower, 8, 8, 20261126},
        {{"STRETCH"}, HabitGardenPlant::Tulip, 5, 5, 20261128},
    }},
    3,
};

struct BouquetFooter {
    static constexpr int margin = kMargin;
    static constexpr int arrow_width = 68;
    static constexpr int gap = 4;
    int y;
    int left;
    int right;
    int split;

    BouquetFooter(int width, int height)
        : y(height - 63), left(margin + arrow_width + gap),
          right(width - left), split(width / 2 - 7) {}
};

void render_bouquet(Canvas &c, const HabitGardenBouquet &bouquet)
{
    constexpr const char *months[] = {"January", "February", "March", "April", "May", "June",
        "July", "August", "September", "October", "November", "December"};
    const bool portrait = c.height() > c.width();
    const int card_width = std::min<int>(c.width() - 2 * kMargin, 480);
    const int left = (c.width() - card_width) / 2;
    const int bottom = portrait ? 655 : 410;
    c.draw_rect(left, 106, card_width, bottom - 106, kLight);
    c.draw_rect(left + 5, 111, card_width - 10, bottom - 116, kBlack);

    char title[26];
    const unsigned month = bouquet.month % 100U;
    std::snprintf(title, sizeof(title), "%s %u", months[month - 1],
                  static_cast<unsigned>(bouquet.month / 100U));
    centered(c, 126, title, 3);
    char summary[32];
    const unsigned total = bouquet.total();
    std::snprintf(summary, sizeof(summary), "%u %s", total, total == 1 ? "stem" : "stems");
    centered(c, 155, summary, 2, kGray);
    illustration(c, bouquet, portrait ? 198 : 178, portrait ? 143 : 66);

    const int legend_y = bottom - 40;
    const int column_width = (card_width - 32) / 3;
    c.draw_line(left + 20, legend_y - 8, left + card_width - 21, legend_y - 8, kLight);
    for (size_t type = 0; type < bouquet.stems.size(); ++type) {
        const int center = left + 16 + column_width * static_cast<int>(type) + column_width / 2;
        const int name_width = static_cast<int>(std::strlen(kPlants[type])) * 12;
        c.draw_text(center - name_width / 2, legend_y, kPlants[type], 2);
        char stems[8];
        std::snprintf(stems, sizeof(stems), "%u", static_cast<unsigned>(bouquet.stems[type]));
        c.draw_text(center - static_cast<int>(std::strlen(stems)) * 6, legend_y + 17, stems, 2, kGray);
    }
}

void render_bouquets(Canvas &c, const HabitGardenState &garden, size_t index)
{
    const BouquetFooter footer(c.width(), c.height());
    if (garden.bouquet_count == 0) {
        centered(c, 146, "No bouquets yet", 3);
        centered(c, 183, "A new month harvests your check-ins.", 2, kGray);
        button(c, c.width() / 2 - 96, footer.y, 192, 38, "Test bouquet");
        return;
    }
    render_bouquet(c, garden.bouquets[index]);
    button(c, footer.left, footer.y, footer.split - footer.left - 2, 38, "Achieved");
    button(c, footer.split + 2, footer.y, footer.right - footer.split - 2, 38, "Test bouquet");
    if (index + 1 < garden.bouquet_count) {
        button(c, kMargin, footer.y, BouquetFooter::arrow_width, 38, "Older");
    }
    if (index > 0) {
        button(c, c.width() - kMargin - BouquetFooter::arrow_width,
               footer.y, BouquetFooter::arrow_width, 38, "Newer");
    }
}

constexpr uint32_t kFirstTestDay = 20261101;
constexpr uint32_t kLastTestDay = 20261130;
constexpr uint32_t kTestHarvestDay = 20261201;
constexpr int kTestRowY = 126;
constexpr int kTestRowHeight = 68;
constexpr int kTestFooterOffset = 63;
constexpr int kTestControlHeight = 42;

void start_test_harvest(HabitGardenUi &ui)
{
    ui.test = {};
    ui.test.day = kFirstTestDay;
    habit_garden_plant(ui.test.garden, "Read", 1, HabitGardenPlant::Rose);
    habit_garden_plant(ui.test.garden, "Walk", 2, HabitGardenPlant::Sunflower);
    habit_garden_plant(ui.test.garden, "Stretch", 1, HabitGardenPlant::Tulip);
    ui.page = HabitGardenPage::TestCheckIns;
}

void test_button(Canvas &canvas, int column, const char *label, bool active = false)
{
    const int width = (canvas.width() - 2 * kMargin) / 3;
    button(canvas, kMargin + column * width, canvas.height() - kTestFooterOffset,
           width - 4, kTestControlHeight, label, active);
}

void render_test_check_ins(Canvas &canvas, const HabitGardenTestRun &test)
{
    char day[25];
    std::snprintf(day, sizeof(day), "Sample day %u", static_cast<unsigned>(test.day % 100U));
    canvas.draw_text(kMargin, 92, day, 2, kGray);
    for (size_t i = 0; i < test.garden.count; ++i) {
        const auto &habit = test.garden.habits[i];
        const int y = kTestRowY + static_cast<int>(i) * kTestRowHeight;
        canvas.draw_rect(kMargin, y, canvas.width() - 2 * kMargin, kTestRowHeight - 5);
        growth(canvas, kMargin + 32, y + 32, habit, 1);
        canvas.draw_text(kMargin + 62, y + 12, habit.name.data(), 3);
        char progress[26];
        std::snprintf(progress, sizeof(progress), "%s %u/%u", kPlants[static_cast<size_t>(habit.plant)],
                      static_cast<unsigned>(habit.completed_days), static_cast<unsigned>(habit.bloom_days));
        canvas.draw_text(kMargin + 62, y + 40, progress, 2, kGray);
        const bool finished = habit_garden_complete(habit);
        const bool checked_in = habit.last_completed_day == test.day;
        button(canvas, canvas.width() - kMargin - 120, y + 11, 106, 42,
               finished ? "Bloomed" : checked_in ? "Done" : "Mark", finished || checked_in);
    }

    char stems[24];
    std::snprintf(stems, sizeof(stems), "%u sample stems", test.garden.current.total());
    canvas.draw_text(kMargin, 350, stems, 2, kGray);
    test_button(canvas, 0, "Exit test");
    if (test.day < kLastTestDay) {
        test_button(canvas, 1, "Next day");
    }
    if (test.garden.current.total()) {
        test_button(canvas, 2, "Harvest", true);
    }
}

void render_test(Canvas &c, const HabitGardenUi &ui)
{
    c.draw_text(kMargin, 16, "Bouquet test", 4);
    c.draw_text(kMargin, 61, "Sample data", 2, kGray);
    if (ui.page == HabitGardenPage::TestCheckIns) {
        render_test_check_ins(c, ui.test);
        return;
    }

    const bool simulated = ui.test.garden.bouquet_count > 0;
    const auto &bouquet = simulated ? ui.test.garden.bouquets[0] : kTestBouquet;
    if (ui.page == HabitGardenPage::TestAchievements) {
        render_achievements(c, bouquet, simulated ? &ui.test.harvest : &kTestHarvest, 0);
    } else {
        render_bouquet(c, bouquet);
        test_button(c, 0, "Exit test");
        test_button(c, 1, simulated ? "Try again" : "Try harvest");
        test_button(c, 2, "Achieved");
    }
}

bool bouquet_card_at(int width, int height, int x, int y)
{
    const int card_width = std::min(width - 2 * kMargin, 480);
    const int left = (width - card_width) / 2;
    return x >= left && x < left + card_width && y >= 106 && y < (height > width ? 655 : 410);
}

HabitGardenAction press_test(HabitGardenUi &ui, int width, int height, int x, int y)
{
    if (ui.page == HabitGardenPage::TestAchievements) {
        if (x >= width / 2 - 60 && x < width / 2 + 60 && y >= height - 68 && y < height - 22) {
            ui.page = HabitGardenPage::TestBouquet;
            return HabitGardenAction::Redraw;
        }
        return HabitGardenAction::None;
    }

    const int control_width = (width - 2 * kMargin) / 3;
    if (y >= height - kTestFooterOffset && y < height - kTestFooterOffset + kTestControlHeight &&
        x >= kMargin && x < kMargin + 3 * control_width) {
        const int column = (x - kMargin) / control_width;
        if (column == 0) {
            ui.test = {};
            ui.page = HabitGardenPage::Bouquets;
        } else if (ui.page == HabitGardenPage::TestBouquet) {
            if (column == 1) {
                start_test_harvest(ui);
            } else {
                ui.page = HabitGardenPage::TestAchievements;
            }
        } else if (column == 1 && ui.test.day < kLastTestDay) {
            ++ui.test.day;
        } else if (column == 2 && ui.test.garden.current.total() &&
                   habit_garden_advance_month(ui.test.garden, kTestHarvestDay, &ui.test.harvest)) {
            ui.page = HabitGardenPage::TestBouquet;
        } else {
            return HabitGardenAction::None;
        }
        return HabitGardenAction::Redraw;
    }
    if (ui.page == HabitGardenPage::TestBouquet && bouquet_card_at(width, height, x, y)) {
        ui.page = HabitGardenPage::TestAchievements;
        return HabitGardenAction::Redraw;
    }
    if (ui.page == HabitGardenPage::TestCheckIns && x >= kMargin && x < width - kMargin && y >= kTestRowY) {
        const int offset = y - kTestRowY;
        const size_t index = offset / kTestRowHeight;
        if (index < ui.test.garden.count && offset % kTestRowHeight < kTestRowHeight - 5 &&
            habit_garden_check_in(ui.test.garden, index, ui.test.day) == HabitGardenCheckIn::Recorded) {
            return HabitGardenAction::Redraw;
        }
    }
    return HabitGardenAction::None;
}

}

void habit_garden_render(Canvas &c, const HabitGardenState &garden, const HabitGardenUi &ui,
                         uint32_t today, const char *notice, const HabitGardenHarvest *harvest)
{
    c.clear();
    if (habit_garden_is_test_page(ui.page)) {
        render_test(c, ui);
        return;
    }
    if (ui.page == HabitGardenPage::Add || ui.page == HabitGardenPage::Edit) {
        render_add(c, ui);
        if (notice) {
            c.draw_text(kFormMargin, c.height() - 18, notice, 2, kGray);
        }
        return;
    }

    if (ui.page == HabitGardenPage::ConfirmDelete) {
        c.draw_text(kMargin, 30, "Delete this habit?", 4);
        c.draw_text(kMargin, 91, ui.name.data(), 2);
        c.draw_text(kMargin, 125, "Its check-in progress will be removed.", 2, kGray);
        button(c, kMargin, 178, 152, 49, "Keep habit");
        button(c, c.width() - kMargin - 152, 178, 152, 49, "Delete", true);
        if (notice) {
            c.draw_text(kMargin, c.height() - 18, notice, 2, kGray);
        }
        return;
    }

    c.draw_text(kMargin, 16, "Habit Garden", 4);
    const int tab = (c.width() - 2 * kMargin) / 3;
    button(c, kMargin, kTabsY, tab - 3, kTabsHeight, "Today", ui.page == HabitGardenPage::Today);
    button(c, kMargin + tab, kTabsY, tab - 3, kTabsHeight, "Garden", ui.page == HabitGardenPage::Garden);
    button(c, kMargin + 2 * tab, kTabsY, tab - 3, kTabsHeight, "Bouquets", ui.page == HabitGardenPage::Bouquets || ui.page == HabitGardenPage::Achievements);
    if (ui.page == HabitGardenPage::Bouquets) {
        render_bouquets(c, garden, ui.bouquet);
    } else if (ui.page == HabitGardenPage::Achievements) {
        render_achievements(c, garden.bouquets[ui.bouquet], harvest, ui.achievement_page);
    } else {
        size_t visible_count = 0;
        const auto indices = visible_habits(garden, ui.page, visible_count);
        char subtitle[24];
        if (ui.page == HabitGardenPage::Garden) {
            std::snprintf(subtitle, sizeof(subtitle), "%u stems this month", garden.current.total());
        } else {
            unsigned checked = 0;
            for (size_t i = 0; i < visible_count; ++i) {
                checked += today != 0 && garden.habits[indices[i]].last_completed_day == today;
            }
            if (visible_count) {
                std::snprintf(subtitle, sizeof(subtitle), "%u of %u done", checked,
                              static_cast<unsigned>(visible_count));
            } else {
                std::snprintf(subtitle, sizeof(subtitle), "No active habits");
            }
        }
        c.draw_text(kMargin, 103, subtitle, 2, kGray);
        const HabitListLayout list(c.width(), c.height(), visible_count, ui.habit_page);
        if (list.pages > 1) {
            char page_label[28];
            std::snprintf(page_label, sizeof(page_label), "%u / %u",
                          static_cast<unsigned>(list.page + 1), static_cast<unsigned>(list.pages));
            c.draw_text(c.width() - kMargin - static_cast<int>(std::strlen(page_label)) * 12,
                        103, page_label, 2, kGray);
        }
        const bool portrait = c.height() > c.width();
        const int card_height = list.row_height - kCardGap;
        const bool today_page = ui.page == HabitGardenPage::Today;
        const int text_x = kMargin + (portrait ? 88 : 66);
        constexpr int mark_width = 92;
        const int mark_x = c.width() - kMargin - mark_width - 10;
        const int text_width = mark_x - text_x - 12;

        for (size_t i = list.first; i < list.end; ++i) {
            const auto &habit = garden.habits[indices[i]];
            const bool done = today != 0 && habit.last_completed_day == today;
            const int y = kRowY + static_cast<int>(i - list.first) * list.row_height;
            const int middle = y + card_height / 2;
            c.draw_rect(kMargin, y, c.width() - 2 * kMargin, card_height);
            growth(c, kMargin + (portrait ? 42 : 31), middle, habit, portrait ? 2 : 1);

            c.draw_text(text_x, middle - 21, habit.name.data(), 2);
            char status[35];
            if (habit.completed_days < habit.bloom_days) {
                std::snprintf(status, sizeof(status), "%s  %u/%u",
                              kPlants[static_cast<size_t>(habit.plant)],
                              static_cast<unsigned>(habit.completed_days), static_cast<unsigned>(habit.bloom_days));
            } else {
                std::snprintf(status, sizeof(status), "%s  %u days",
                              kPlants[static_cast<size_t>(habit.plant)],
                              static_cast<unsigned>(habit.completed_days));
            }
            c.draw_text(text_x, middle - 1, status, 2, kGray);
            const unsigned steps = std::min<unsigned>(14, 14U * habit.completed_days / habit.bloom_days);
            const int segment = std::min(17, text_width / 14);
            for (unsigned j = 0; j < 14; ++j) {
                c.fill_rect(text_x + static_cast<int>(j) * segment, middle + 18,
                            segment - 3, card_height <= 50 ? 3 : 5, j < steps ? kBlack : kLight);
            }
            const int mark_height = portrait ? 58 : std::min(48, card_height - 8);
            button(c, mark_x, middle - mark_height / 2, mark_width, mark_height,
                   today_page ? (done ? "Done" : "Mark") : "Edit", today_page && done);
        }
        if (list.page > 0) {
            habit_page_arrow(c, kMargin, list.footer_y, false);
        }
        if (list.page + 1 < list.pages) {
            habit_page_arrow(c, c.width() - kMargin - kPageArrowWidth, list.footer_y, true);
        }
        if (garden.count < garden.habits.size()) {
            button(c, list.add_left, list.footer_y, list.add_right - list.add_left,
                   kAddHabitHeight, "+ Plant a habit");
        }
    }

    if (notice) {
        c.draw_text(kMargin, c.height() - 18, notice, 2, kGray);
    }
}

HabitGardenAction habit_garden_press(HabitGardenUi &ui, const HabitGardenState &garden,
                                     int width, int height, int x, int y)
{
    if (habit_garden_is_test_page(ui.page)) {
        return press_test(ui, width, height, x, y);
    }
    if (ui.page == HabitGardenPage::Add || ui.page == HabitGardenPage::Edit) {
        return press_add(ui, AddLayout(width, height), x, y);
    }
    if (ui.page == HabitGardenPage::ConfirmDelete) {
        if (y >= 178 && y < 227 && x >= kMargin && x < kMargin + 152) {
            ui.page = HabitGardenPage::Edit;
            return HabitGardenAction::Redraw;
        }
        if (y >= 178 && y < 227 && x >= width - kMargin - 152 && x < width - kMargin) {
            return HabitGardenAction::Delete;
        }
        return HabitGardenAction::None;
    }
    if (x < kMargin || x >= width - kMargin) {
        return HabitGardenAction::None;
    }

    if (y >= kTabsY && y < kTabsY + kTabsHeight) {
        const int tab = std::min(2, (x - kMargin) / ((width - 2 * kMargin) / 3));
        ui.page = static_cast<HabitGardenPage>(tab);
        return HabitGardenAction::Redraw;
    }
    if (ui.page == HabitGardenPage::Bouquets) {
        const BouquetFooter footer(width, height);
        if (y >= footer.y && y < footer.y + 38) {
            if (!garden.bouquet_count) {
                if (x >= width / 2 - 96 && x < width / 2 + 96) {
                    ui.page = HabitGardenPage::TestBouquet;
                    return HabitGardenAction::Redraw;
                }
            } else if (x < kMargin + BouquetFooter::arrow_width && ui.bouquet + 1 < garden.bouquet_count) {
                ++ui.bouquet;
                return HabitGardenAction::Redraw;
            } else if (x >= width - kMargin - BouquetFooter::arrow_width && ui.bouquet > 0) {
                --ui.bouquet;
                return HabitGardenAction::Redraw;
            } else if (x >= footer.left && x < footer.split - 2) {
                return HabitGardenAction::OpenBouquet;
            } else if (x >= footer.split + 2 && x < footer.right) {
                ui.page = HabitGardenPage::TestBouquet;
                return HabitGardenAction::Redraw;
            }
        }
        return garden.bouquet_count && bouquet_card_at(width, height, x, y)
                   ? HabitGardenAction::OpenBouquet : HabitGardenAction::None;
    }
    if (ui.page == HabitGardenPage::Achievements) {
        if (y < height - 68 || y >= height - 68 + kAddHabitHeight) {
            return HabitGardenAction::None;
        }
        if (x >= width / 2 - 60 && x < width / 2 + 60) {
            ui.page = HabitGardenPage::Bouquets;
        } else if (x < kMargin + kPageArrowWidth && ui.achievement_page > 0) {
            --ui.achievement_page;
        } else if (x >= width - kMargin - kPageArrowWidth &&
                   (ui.achievement_page + 1) * kHabitGardenHabitsPerPage < ui.achievement_count) {
            ++ui.achievement_page;
        } else {
            return HabitGardenAction::None;
        }
        return HabitGardenAction::Redraw;
    }

    size_t visible_count = 0;
    const auto indices = visible_habits(garden, ui.page, visible_count);
    const HabitListLayout list(width, height, visible_count, ui.habit_page);
    if (y >= list.footer_y && y < list.footer_y + kAddHabitHeight) {
        if (x < kMargin + kPageArrowWidth && list.page > 0) {
            ui.habit_page = list.page - 1;
        } else if (x >= width - kMargin - kPageArrowWidth && list.page + 1 < list.pages) {
            ui.habit_page = list.page + 1;
        } else if (x >= list.add_left && x < list.add_right && garden.count < garden.habits.size()) {
            ui.name = {};
            ui.bloom_days = 7;
            ui.plant = HabitGardenPlant::Sunflower;
            ui.numbers = false;
            ui.page = HabitGardenPage::Add;
        } else {
            return HabitGardenAction::None;
        }
        return HabitGardenAction::Redraw;
    }
    if (y >= kRowY) {
        const int offset = y - kRowY;
        const size_t index = list.first + offset / list.row_height;
        if (index < list.end && offset % list.row_height < list.row_height - kCardGap) {
            ui.habit = indices[index];
            if (ui.page == HabitGardenPage::Today) {
                return HabitGardenAction::CheckIn;
            }
            const auto &habit = garden.habits[ui.habit];
            ui.name = habit.name;
            ui.plant = habit.plant;
            ui.bloom_days = habit.bloom_days;
            ui.numbers = false;
            ui.page = HabitGardenPage::Edit;
            return HabitGardenAction::Redraw;
        }
    }
    return HabitGardenAction::None;
}
