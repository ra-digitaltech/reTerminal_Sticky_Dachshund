
#include "mood_tracker_pages.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {

// ======================================================
// DISPLAY CONFIGURATION
// ======================================================

constexpr int kScreenWidth = 480;
constexpr int kScreenHeight = 800;

constexpr GrayLevel kBlack = GrayLevel::Black;
constexpr GrayLevel kWhite = GrayLevel::White;
constexpr GrayLevel kGray = GrayLevel::DarkGray;
constexpr GrayLevel kLightGray = GrayLevel::LightGray;

// ======================================================
// TOUCH AND LAYOUT RECTANGLES
// ======================================================

struct Rect {

    int x;
    int y;
    int width;
    int height;

    bool contains(int px, int py) const
    {
        return px >= x &&
               py >= y &&
               px < x + width &&
               py < y + height;
    }
};

// Header

constexpr Rect kBackRect = {
    0, 0, 70, 80
};

// Mood choices

constexpr Rect kMoodRects[] = {
    {10, 178, 88, 128},
    {103, 178, 88, 128},
    {196, 178, 88, 128},
    {289, 178, 88, 128},
    {382, 178, 88, 128}
};

// Physical energy

constexpr Rect kEnergyRects[] = {
    {20, 382, 140, 62},
    {170, 382, 140, 62},
    {320, 382, 140, 62}
};

constexpr Rect kEnergyClearRect = {
    180, 453, 120, 35
};

// Daily check-in controls

constexpr Rect kHolisticRect = {
    20, 504, 440, 58
};

constexpr Rect kActivitiesRect = {
    20, 575, 440, 58
};

constexpr Rect kSaveRect = {
    20, 647, 440, 60
};

// Holistic questions

constexpr Rect kClarityRects[] = {
    {20, 180, 140, 65},
    {170, 180, 140, 65},
    {320, 180, 140, 65}
};

constexpr Rect kPeaceRects[] = {
    {20, 330, 140, 65},
    {170, 330, 140, 65},
    {320, 330, 140, 65}
};

constexpr Rect kSleepRects[] = {
    {20, 480, 140, 65},
    {170, 480, 140, 65},
    {320, 480, 140, 65}
};

constexpr Rect kClaritySkipRect = {
    180, 255, 120, 35
};

constexpr Rect kPeaceSkipRect = {
    180, 405, 120, 35
};

constexpr Rect kSleepSkipRect = {
    180, 555, 120, 35
};

constexpr Rect kHolisticActivitiesRect = {
    20, 620, 440, 56
};

constexpr Rect kHolisticDoneRect = {
    20, 690, 440, 58
};

// Activity selection

constexpr Rect kActivityRects[] = {
    {20, 160, 140, 104},
    {170, 160, 140, 104},
    {320, 160, 140, 104},

    {20, 274, 140, 104},
    {170, 274, 140, 104},
    {320, 274, 140, 104},

    {20, 388, 140, 104},
    {170, 388, 140, 104},
    {320, 388, 140, 104},

    {20, 502, 140, 104},
    {170, 502, 140, 104},
    {320, 502, 140, 104}
};

constexpr Rect kActivitiesDoneRect = {
    20, 690, 440, 58
};

// Main navigation

constexpr Rect kTodayTab = {
    0, 744, 160, 56
};

constexpr Rect kHistoryTab = {
    160, 744, 160, 56
};

constexpr Rect kInsightsTab = {
    320, 744, 160, 56
};

// Future history navigation

constexpr Rect kPreviousMonthRect = {
    15, 100, 65, 65
};

constexpr Rect kNextMonthRect = {
    400, 100, 65, 65
};

// Future statistics period controls

constexpr Rect kPeriodRects[] = {
    {15, 105, 105, 50},
    {130, 105, 105, 50},
    {245, 105, 105, 50},
    {360, 105, 105, 50}
};

// ======================================================
// DATA MAPPING TABLES
// ======================================================

constexpr MoodLevel kMoodValues[] = {
    MoodLevel::Difficult,
    MoodLevel::Low,
    MoodLevel::Okay,
    MoodLevel::Good,
    MoodLevel::Amazing
};

constexpr MoodTrackerAction kMoodActions[] = {
    MoodTrackerAction::MoodDifficult,
    MoodTrackerAction::MoodLow,
    MoodTrackerAction::MoodOkay,
    MoodTrackerAction::MoodGood,
    MoodTrackerAction::MoodAmazing
};

constexpr EnergyLevel kEnergyValues[] = {
    EnergyLevel::Low,
    EnergyLevel::Balanced,
    EnergyLevel::High
};

constexpr MoodTrackerAction kEnergyActions[] = {
    MoodTrackerAction::EnergyLow,
    MoodTrackerAction::EnergyBalanced,
    MoodTrackerAction::EnergyHigh
};

constexpr MentalClarity kClarityValues[] = {
    MentalClarity::Cloudy,
    MentalClarity::Normal,
    MentalClarity::Clear
};

constexpr MoodTrackerAction kClarityActions[] = {
    MoodTrackerAction::ClarityCloudy,
    MoodTrackerAction::ClarityNormal,
    MoodTrackerAction::ClarityClear
};

constexpr InnerPeace kPeaceValues[] = {
    InnerPeace::Restless,
    InnerPeace::Balanced,
    InnerPeace::Calm
};

constexpr MoodTrackerAction kPeaceActions[] = {
    MoodTrackerAction::PeaceRestless,
    MoodTrackerAction::PeaceBalanced,
    MoodTrackerAction::PeaceCalm
};

constexpr SleepQuality kSleepValues[] = {
    SleepQuality::Poor,
    SleepQuality::Okay,
    SleepQuality::Restful
};

constexpr MoodTrackerAction kSleepActions[] = {
    MoodTrackerAction::SleepPoor,
    MoodTrackerAction::SleepOkay,
    MoodTrackerAction::SleepRestful
};

constexpr MoodActivity kActivityValues[] = {
    MoodActivity::Work,
    MoodActivity::Exercise,
    MoodActivity::Nature,
    MoodActivity::Meditation,
    MoodActivity::Family,
    MoodActivity::Friends,
    MoodActivity::Creativity,
    MoodActivity::Music,
    MoodActivity::Relaxation,
    MoodActivity::Travel,
    MoodActivity::SelfCare,
    MoodActivity::Spirituality
};

constexpr MoodTrackerAction kActivityActions[] = {
    MoodTrackerAction::ActivityWork,
    MoodTrackerAction::ActivityExercise,
    MoodTrackerAction::ActivityNature,
    MoodTrackerAction::ActivityMeditation,
    MoodTrackerAction::ActivityFamily,
    MoodTrackerAction::ActivityFriends,
    MoodTrackerAction::ActivityCreativity,
    MoodTrackerAction::ActivityMusic,
    MoodTrackerAction::ActivityRelaxation,
    MoodTrackerAction::ActivityTravel,
    MoodTrackerAction::ActivitySelfCare,
    MoodTrackerAction::ActivitySpirituality
};

constexpr MoodTrackerPeriod kPeriodValues[] = {
    MoodTrackerPeriod::Week,
    MoodTrackerPeriod::Month,
    MoodTrackerPeriod::Year,
    MoodTrackerPeriod::AllTime
};

constexpr MoodTrackerAction kPeriodActions[] = {
    MoodTrackerAction::PeriodWeek,
    MoodTrackerAction::PeriodMonth,
    MoodTrackerAction::PeriodYear,
    MoodTrackerAction::PeriodAllTime
};

// ======================================================
// GENERIC TEXT HELPERS
// ======================================================

int text_width(
    const char *text,
    int scale)
{
    if (text == nullptr ||
        text[0] == '\0') {

        return 0;
    }

    return
        (static_cast<int>(std::strlen(text)) * 6 - 1)
        * scale;
}

uint8_t fit_text(
    const char *text,
    int maximum_width,
    uint8_t maximum_scale)
{
    uint8_t scale = maximum_scale;

    while (scale > 1U &&
           text_width(text, scale) >
               maximum_width) {

        --scale;
    }

    return scale;
}

void draw_centered(
    Canvas &canvas,
    int y,
    const char *text,
    uint8_t scale,
    GrayLevel color = kBlack)
{
    const int x =
        (kScreenWidth -
         text_width(text, scale)) / 2;

    canvas.draw_text(
        x, y, text, scale, color);
}

void draw_centered_in_rect(
    Canvas &canvas,
    const Rect &rect,
    const char *text,
    uint8_t maximum_scale,
    GrayLevel color = kBlack)
{
    const uint8_t scale =
        fit_text(
            text,
            rect.width - 12,
            maximum_scale);

    const int x =
        rect.x +
        (rect.width -
         text_width(text, scale)) / 2;

    const int y =
        rect.y +
        (rect.height -
         7 * scale) / 2;

    canvas.draw_text(
        x, y, text, scale, color);
}

// ======================================================
// UI PRIMITIVES
// ======================================================

void begin_page(Canvas &canvas)
{
    canvas.set_rotation(
        CanvasRotation::Deg90CounterClockwise);

    canvas.clear(kWhite);
}

void draw_divider(
    Canvas &canvas,
    int y)
{
    canvas.draw_line(
        20, y, 460, y, kBlack);
}

void draw_double_rect(
    Canvas &canvas,
    const Rect &rect,
    GrayLevel color = kBlack)
{
    canvas.draw_rect(
        rect.x,
        rect.y,
        rect.width,
        rect.height,
        color);

    canvas.draw_rect(
        rect.x + 2,
        rect.y + 2,
        rect.width - 4,
        rect.height - 4,
        color);
}

void draw_back_arrow(Canvas &canvas)
{
    for (int offset = 0;
         offset < 3;
         ++offset) {

        canvas.draw_line(
            20, 33 + offset,
            35, 18 + offset,
            kBlack);

        canvas.draw_line(
            20, 33 + offset,
            35, 48 + offset,
            kBlack);
    }

    canvas.fill_rect(
        20, 33, 38, 3, kBlack);
}

void draw_header(
    Canvas &canvas,
    const char *title)
{
    draw_back_arrow(canvas);

    const Rect title_rect = {
        70, 8, 395, 60
    };

    draw_centered_in_rect(
        canvas,
        title_rect,
        title,
        3);

    draw_divider(canvas, 75);
}

void draw_button(
    Canvas &canvas,
    const Rect &rect,
    const char *label,
    bool selected,
    uint8_t scale = 2,
    bool enabled = true)
{
    GrayLevel foreground = kBlack;

    if (!enabled) {

        canvas.draw_rect(
            rect.x,
            rect.y,
            rect.width,
            rect.height,
            kLightGray);

        foreground = kGray;

    } else if (selected) {

        canvas.fill_rect(
            rect.x,
            rect.y,
            rect.width,
            rect.height,
            kBlack);

        foreground = kWhite;

    } else {

        draw_double_rect(
            canvas,
            rect);
    }

    draw_centered_in_rect(
        canvas,
        rect,
        label,
        scale,
        foreground);
}

void draw_skip(
    Canvas &canvas,
    const Rect &rect,
    bool selected)
{
    draw_centered_in_rect(
        canvas,
        rect,
        selected ? "SKIPPED" : "SKIP",
        2,
        kGray);
}

// ======================================================
// BOTTOM NAVIGATION
// ======================================================

void draw_navigation(
    Canvas &canvas,
    MoodTrackerPage page)
{
    canvas.draw_line(
        0, 744, 479, 744, kBlack);

    const bool today =
        page == MoodTrackerPage::Today;

    const bool history =
        page == MoodTrackerPage::History;

    const bool insights =
        page == MoodTrackerPage::Insights;

    draw_centered_in_rect(
        canvas,
        kTodayTab,
        "TODAY",
        2);

    draw_centered_in_rect(
        canvas,
        kHistoryTab,
        "HISTORY",
        2);

    draw_centered_in_rect(
        canvas,
        kInsightsTab,
        "INSIGHTS",
        2);

    if (today) {

        canvas.fill_rect(
            25, 790, 110, 4, kBlack);
    }

    if (history) {

        canvas.fill_rect(
            185, 790, 110, 4, kBlack);
    }

    if (insights) {

        canvas.fill_rect(
            345, 790, 110, 4, kBlack);
    }
}

// ======================================================
// DATE FORMATTING
// ======================================================

void format_date(
    uint32_t date_key,
    char *buffer,
    size_t buffer_size)
{
    static constexpr const char *kMonths[] = {

        "",
        "JANUARY",
        "FEBRUARY",
        "MARCH",
        "APRIL",
        "MAY",
        "JUNE",
        "JULY",
        "AUGUST",
        "SEPTEMBER",
        "OCTOBER",
        "NOVEMBER",
        "DECEMBER"
    };

    if (!mood_tracker_is_valid_date(date_key)) {

        std::snprintf(
            buffer,
            buffer_size,
            "DATE UNAVAILABLE");

        return;
    }

    const unsigned year =
        date_key / 10000U;

    const unsigned month =
        (date_key / 100U) % 100U;

    const unsigned day =
        date_key % 100U;

    std::snprintf(
        buffer,
        buffer_size,
        "%u %s %u",
        day,
        kMonths[month],
        year);
}

// ======================================================
// MOOD FACE DRAWING
// ======================================================

void draw_thick_line(
    Canvas &canvas,
    int x0,
    int y0,
    int x1,
    int y1,
    GrayLevel color)
{
    canvas.draw_line(
        x0, y0, x1, y1, color);

    canvas.draw_line(
        x0, y0 + 1,
        x1, y1 + 1,
        color);
}

void draw_sparkle(
    Canvas &canvas,
    int x,
    int y,
    int radius,
    GrayLevel color)
{
    canvas.draw_line(
        x - radius,
        y,
        x + radius,
        y,
        color);

    canvas.draw_line(
        x,
        y - radius,
        x,
        y + radius,
        color);
}

void draw_mood_face(
    Canvas &canvas,
    int cx,
    int cy,
    MoodLevel mood,
    GrayLevel color = kBlack)
{
    constexpr int radius = 30;

    canvas.draw_circle(
        cx, cy, radius, color);

    canvas.draw_circle(
        cx, cy, radius - 1, color);

    // Eyes

    canvas.fill_circle(
        cx - 10,
        cy - 8,
        3,
        color);

    canvas.fill_circle(
        cx + 10,
        cy - 8,
        3,
        color);

    // Facial expression

    switch (mood) {

    case MoodLevel::Amazing:

        draw_thick_line(
            canvas,
            cx - 14, cy + 3,
            cx - 9, cy + 14,
            color);

        draw_thick_line(
            canvas,
            cx - 9, cy + 14,
            cx + 9, cy + 14,
            color);

        draw_thick_line(
            canvas,
            cx + 9, cy + 14,
            cx + 14, cy + 3,
            color);

        draw_thick_line(
            canvas,
            cx - 14, cy + 3,
            cx + 14, cy + 3,
            color);

        draw_sparkle(
            canvas,
            cx - 26,
            cy - 29,
            4,
            color);

        draw_sparkle(
            canvas,
            cx + 26,
            cy - 29,
            4,
            color);

        break;

    case MoodLevel::Good:

        draw_thick_line(
            canvas,
            cx - 13, cy + 4,
            cx - 6, cy + 12,
            color);

        draw_thick_line(
            canvas,
            cx - 6, cy + 12,
            cx + 6, cy + 12,
            color);

        draw_thick_line(
            canvas,
            cx + 6, cy + 12,
            cx + 13, cy + 4,
            color);

        break;

    case MoodLevel::Okay:

        draw_thick_line(
            canvas,
            cx - 11, cy + 8,
            cx + 11, cy + 8,
            color);

        break;

    case MoodLevel::Low:

        draw_thick_line(
            canvas,
            cx - 11, cy + 13,
            cx - 5, cy + 6,
            color);

        draw_thick_line(
            canvas,
            cx - 5, cy + 6,
            cx + 5, cy + 6,
            color);

        draw_thick_line(
            canvas,
            cx + 5, cy + 6,
            cx + 11, cy + 13,
            color);

        break;

    case MoodLevel::Difficult:

        draw_thick_line(
            canvas,
            cx - 13, cy + 15,
            cx - 6, cy + 4,
            color);

        draw_thick_line(
            canvas,
            cx - 6, cy + 4,
            cx + 6, cy + 4,
            color);

        draw_thick_line(
            canvas,
            cx + 6, cy + 4,
            cx + 13, cy + 15,
            color);

        // A little tear

        canvas.draw_line(
            cx + 14, cy - 1,
            cx + 11, cy + 6,
            color);

        canvas.draw_line(
            cx + 14, cy - 1,
            cx + 17, cy + 6,
            color);

        canvas.draw_line(
            cx + 11, cy + 6,
            cx + 17, cy + 6,
            color);

        break;

    case MoodLevel::NotRecorded:
    default:

        canvas.draw_text(
            cx - 5,
            cy + 3,
            "?",
            2,
            color);

        break;
    }
}

void draw_mood_card(
    Canvas &canvas,
    const Rect &rect,
    MoodLevel mood,
    bool selected)
{
    if (selected) {

        draw_double_rect(
            canvas,
            rect,
            kBlack);
    }

    draw_mood_face(
        canvas,
        rect.x + rect.width / 2,
        rect.y + 43,
        mood,
        kBlack);

    const Rect label_rect = {
        rect.x + 2,
        rect.y + 80,
        rect.width - 4,
        28
    };

    draw_centered_in_rect(
        canvas,
        label_rect,
        mood_tracker_mood_label(mood),
        2);

    const int indicator_x =
        rect.x + rect.width / 2;

    const int indicator_y =
        rect.y + 113;

    if (selected) {

        canvas.fill_circle(
            indicator_x,
            indicator_y,
            5,
            kBlack);

    } else {

        canvas.draw_circle(
            indicator_x,
            indicator_y,
            5,
            kBlack);
    }
}

// ======================================================
// ACTIVITY SYMBOLS
// ======================================================

void draw_activity_symbol(
    Canvas &canvas,
    int x,
    int y,
    MoodActivity activity,
    GrayLevel color)
{
    switch (activity) {

    case MoodActivity::Work:

        canvas.draw_rect(
            x - 17, y - 10,
            34, 24, color);

        canvas.draw_rect(
            x - 7, y - 17,
            14, 8, color);

        canvas.draw_line(
            x - 17, y,
            x + 17, y,
            color);

        break;

    case MoodActivity::Exercise:

        canvas.fill_rect(
            x - 21, y - 4,
            42, 8, color);

        canvas.fill_rect(
            x - 21, y - 13,
            7, 26, color);

        canvas.fill_rect(
            x + 14, y - 13,
            7, 26, color);

        break;

    case MoodActivity::Nature:

        canvas.draw_line(
            x, y - 20,
            x - 19, y + 8,
            color);

        canvas.draw_line(
            x, y - 20,
            x + 19, y + 8,
            color);

        canvas.draw_line(
            x - 19, y + 8,
            x + 19, y + 8,
            color);

        canvas.fill_rect(
            x - 3, y + 8,
            6, 12, color);

        break;

    case MoodActivity::Meditation:

        canvas.draw_circle(
            x, y - 10,
            6, color);

        canvas.draw_line(
            x, y - 4,
            x, y + 10,
            color);

        canvas.draw_line(
            x, y + 1,
            x - 16, y + 10,
            color);

        canvas.draw_line(
            x, y + 1,
            x + 16, y + 10,
            color);

        canvas.draw_line(
            x - 16, y + 10,
            x + 16, y + 10,
            color);

        canvas.draw_line(
            x - 18, y + 16,
            x + 18, y + 16,
            color);

        break;

    case MoodActivity::Family:

        canvas.draw_line(
            x - 20, y,
            x, y - 19,
            color);

        canvas.draw_line(
            x, y - 19,
            x + 20, y,
            color);

        canvas.draw_rect(
            x - 15, y,
            30, 20, color);

        canvas.draw_rect(
            x - 4, y + 9,
            8, 11, color);

        break;

    case MoodActivity::Friends:

        canvas.draw_circle(
            x - 10, y - 9,
            6, color);

        canvas.draw_circle(
            x + 10, y - 9,
            6, color);

        canvas.draw_rect(
            x - 18, y,
            16, 16, color);

        canvas.draw_rect(
            x + 2, y,
            16, 16, color);

        break;

    case MoodActivity::Creativity:

        canvas.draw_circle(
            x, y, 17, color);

        canvas.fill_circle(
            x - 7, y - 6,
            3, color);

        canvas.fill_circle(
            x + 7, y - 6,
            3, color);

        canvas.fill_circle(
            x - 7, y + 7,
            3, color);

        canvas.fill_circle(
            x + 7, y + 7,
            3, color);

        break;

    case MoodActivity::Music:

        canvas.fill_circle(
            x - 8, y + 13,
            6, color);

        canvas.fill_rect(
            x - 3, y - 18,
            3, 32, color);

        canvas.draw_line(
            x, y - 18,
            x + 14, y - 12,
            color);

        canvas.draw_line(
            x + 14, y - 12,
            x + 14, y - 4,
            color);

        break;

    case MoodActivity::Relaxation:

        canvas.draw_rect(
            x - 16, y - 8,
            25, 21, color);

        canvas.draw_rect(
            x + 9, y - 5,
            9, 12, color);

        canvas.draw_line(
            x - 20, y + 18,
            x + 20, y + 18,
            color);

        break;

    case MoodActivity::Travel:

        canvas.draw_line(
            x, y - 20,
            x, y + 18,
            color);

        canvas.draw_line(
            x - 20, y + 3,
            x, y - 7,
            color);

        canvas.draw_line(
            x, y - 7,
            x + 20, y + 3,
            color);

        canvas.draw_line(
            x - 9, y + 18,
            x + 9, y + 18,
            color);

        break;

    case MoodActivity::SelfCare:

        canvas.draw_circle(
            x - 8, y - 5,
            9, color);

        canvas.draw_circle(
            x + 8, y - 5,
            9, color);

        canvas.draw_line(
            x - 16, y,
            x, y + 18,
            color);

        canvas.draw_line(
            x + 16, y,
            x, y + 18,
            color);

        break;

    case MoodActivity::Spirituality:

        draw_sparkle(
            canvas, x, y, 20, color);

        canvas.draw_line(
            x - 10, y - 10,
            x + 10, y + 10,
            color);

        canvas.draw_line(
            x - 10, y + 10,
            x + 10, y - 10,
            color);

        break;

    case MoodActivity::None:
    default:

        canvas.draw_circle(
            x, y, 12, color);

        break;
    }
}

void draw_activity_card(
    Canvas &canvas,
    const Rect &rect,
    MoodActivity activity,
    bool selected)
{
    const GrayLevel foreground =
        selected ? kWhite : kBlack;

    if (selected) {

        canvas.fill_rect(
            rect.x,
            rect.y,
            rect.width,
            rect.height,
            kBlack);

    } else {

        draw_double_rect(
            canvas,
            rect);
    }

    draw_activity_symbol(
        canvas,
        rect.x + rect.width / 2,
        rect.y + 34,
        activity,
        foreground);

    const Rect label_rect = {
        rect.x + 4,
        rect.y + 60,
        rect.width - 8,
        28
    };

    draw_centered_in_rect(
        canvas,
        label_rect,
        mood_tracker_activity_label(activity),
        2,
        foreground);

    if (selected) {

        const int x =
            rect.x + rect.width - 18;

        const int y =
            rect.y + 15;

        canvas.draw_line(
            x - 7, y,
            x - 2, y + 5,
            kWhite);

        canvas.draw_line(
            x - 2, y + 5,
            x + 6, y - 6,
            kWhite);
    }
}

unsigned count_selected_activities(
    uint16_t tags)
{
    unsigned count = 0U;

    while (tags != 0U) {

        count += tags & 1U;
        tags >>= 1U;
    }

    return count;
}

// ======================================================
// GENERIC TOUCH MAPPING
// ======================================================

MoodTrackerAction action_in_rects(
    const Rect *rects,
    const MoodTrackerAction *actions,
    size_t count,
    int x,
    int y)
{
    for (size_t index = 0U;
         index < count;
         ++index) {

        if (rects[index].contains(x, y)) {

            return actions[index];
        }
    }

    return MoodTrackerAction::None;
}

template <typename Value>
bool map_action(
    MoodTrackerAction action,
    const MoodTrackerAction *actions,
    const Value *values,
    size_t count,
    Value &output)
{
    for (size_t index = 0U;
         index < count;
         ++index) {

        if (actions[index] == action) {

            output = values[index];

            return true;
        }
    }

    return false;
}

MoodTrackerAction navigation_action(
    int x,
    int y)
{
    if (kTodayTab.contains(x, y)) {

        return MoodTrackerAction::OpenToday;
    }

    if (kHistoryTab.contains(x, y)) {

        return MoodTrackerAction::OpenHistory;
    }

    if (kInsightsTab.contains(x, y)) {

        return MoodTrackerAction::OpenInsights;
    }

    return MoodTrackerAction::None;
}

}  // namespace

// ======================================================
// TODAY PAGE
// ======================================================

void mood_tracker_page_render_today(
    Canvas &canvas,
    const MoodTrackerState &state)
{
    begin_page(canvas);

    draw_header(
        canvas,
        "MOOD TRACKER");

    char date_text[40] = {};

    format_date(
        state.today.date_key,
        date_text,
        sizeof(date_text));

    draw_centered(
        canvas,
        95,
        date_text,
        2,
        kGray);

    draw_centered(
        canvas,
        125,
        "HOW ARE YOU FEELING?",
        3);

    draw_centered(
        canvas,
        157,
        "MELEM BULU MELEM?",
        2);

    // Five daily mood choices

    for (size_t index = 0U;
         index < 5U;
         ++index) {

        draw_mood_card(
            canvas,
            kMoodRects[index],
            kMoodValues[index],
            state.today.mood ==
                kMoodValues[index]);
    }

    draw_divider(canvas, 327);

    draw_centered(
        canvas,
        350,
        "HOW IS YOUR ENERGY?",
        3);

    // Optional physical energy

    for (size_t index = 0U;
         index < 3U;
         ++index) {

        draw_button(
            canvas,
            kEnergyRects[index],
            mood_tracker_energy_label(
                kEnergyValues[index]),
            state.today.energy ==
                kEnergyValues[index],
            2);
    }

    draw_skip(
        canvas,
        kEnergyClearRect,
        state.today.energy ==
            EnergyLevel::NotRecorded);

    // Additional holistic questions

    draw_button(
        canvas,
        kHolisticRect,
        "YOUR INNER WORLD >",
        false,
        3);

    // Daily activities

    char activity_text[40] = {};

    const unsigned activity_count =
        count_selected_activities(
            state.today.activity_tags);

    if (activity_count == 0U) {

        std::snprintf(
            activity_text,
            sizeof(activity_text),
            "DAILY ACTIVITIES >");

    } else {

        std::snprintf(
            activity_text,
            sizeof(activity_text),
            "DAILY ACTIVITIES (%u) >",
            activity_count);
    }

    draw_button(
        canvas,
        kActivitiesRect,
        activity_text,
        false,
        2);

    // Save state

    const bool can_save =
        mood_tracker_state_can_save(state);

    const bool saved =
        state.saved_today &&
        !state.has_unsaved_changes;

    const char *save_label =
        saved ? "CHECK-IN SAVED"
              : "SAVE MY DAY";

    draw_button(
        canvas,
        kSaveRect,
        save_label,
        can_save,
        3,
        can_save || saved);

    // Status message or Florzinha response

    const char *message = nullptr;

    if (state.storage_error) {

        message = "UNABLE TO SAVE. CHECK STORAGE.";

    } else if (
        !mood_tracker_is_valid_date(
            state.today.date_key)) {

        message = "DATE UNAVAILABLE.";

    } else if (saved) {

        message =
            mood_tracker_response(
                state.today.mood,
                state.today.date_key);

    } else if (
        state.today.mood ==
        MoodLevel::NotRecorded) {

        message = "CHOOSE HOW YOU FEEL, BUFU.";

    } else {

        message = "EVERY FEELING IS WELCOME.";
    }

    const Rect message_rect = {
        10, 709, 460, 32
    };

    draw_centered_in_rect(
        canvas,
        message_rect,
        message,
        2,
        kGray);

    draw_navigation(
        canvas,
        MoodTrackerPage::Today);
}

// ======================================================
// YOUR INNER WORLD
// ======================================================

void mood_tracker_page_render_holistic(
    Canvas &canvas,
    const MoodTrackerState &state)
{
    begin_page(canvas);

    draw_header(
        canvas,
        "YOUR INNER WORLD");

    draw_centered(
        canvas,
        102,
        "A LITTLE MELEM MOMENT",
        2,
        kGray);

    // Mental clarity

    draw_centered(
        canvas,
        148,
        "MENTAL CLARITY",
        3);

    for (size_t index = 0U;
         index < 3U;
         ++index) {

        draw_button(
            canvas,
            kClarityRects[index],
            mood_tracker_clarity_label(
                kClarityValues[index]),
            state.today.mental_clarity ==
                kClarityValues[index],
            2);
    }

    draw_skip(
        canvas,
        kClaritySkipRect,
        state.today.mental_clarity ==
            MentalClarity::NotRecorded);

    // Inner peace

    draw_centered(
        canvas,
        298,
        "INNER PEACE",
        3);

    for (size_t index = 0U;
         index < 3U;
         ++index) {

        draw_button(
            canvas,
            kPeaceRects[index],
            mood_tracker_peace_label(
                kPeaceValues[index]),
            state.today.inner_peace ==
                kPeaceValues[index],
            2);
    }

    draw_skip(
        canvas,
        kPeaceSkipRect,
        state.today.inner_peace ==
            InnerPeace::NotRecorded);

    // Sleep quality

    draw_centered(
        canvas,
        448,
        "SLEEP QUALITY",
        3);

    for (size_t index = 0U;
         index < 3U;
         ++index) {

        draw_button(
            canvas,
            kSleepRects[index],
            mood_tracker_sleep_label(
                kSleepValues[index]),
            state.today.sleep_quality ==
                kSleepValues[index],
            2);
    }

    draw_skip(
        canvas,
        kSleepSkipRect,
        state.today.sleep_quality ==
            SleepQuality::NotRecorded);

    draw_centered(
        canvas,
        598,
        "EVERY QUESTION IS OPTIONAL",
        2,
        kGray);

    draw_button(
        canvas,
        kHolisticActivitiesRect,
        "DAILY ACTIVITIES >",
        false,
        3);

    draw_button(
        canvas,
        kHolisticDoneRect,
        "BACK TO TODAY",
        true,
        3);

    draw_centered(
        canvas,
        770,
        "BE GENTLE WITH YOURSELF.",
        2,
        kGray);
}

// ======================================================
// DAILY ACTIVITIES PAGE
// ======================================================

void mood_tracker_page_render_activities(
    Canvas &canvas,
    const MoodTrackerState &state)
{
    begin_page(canvas);

    draw_header(
        canvas,
        "DAILY ACTIVITIES");

    draw_centered(
        canvas,
        100,
        "WHAT DID YOU DO TODAY?",
        3);

    draw_centered(
        canvas,
        133,
        "SELECT EVERYTHING THAT APPLIES",
        2,
        kGray);

    for (size_t index = 0U;
         index < 12U;
         ++index) {

        draw_activity_card(
            canvas,
            kActivityRects[index],
            kActivityValues[index],
            mood_tracker_state_has_activity(
                state,
                kActivityValues[index]));
    }

    char count_text[40] = {};

    std::snprintf(
        count_text,
        sizeof(count_text),
        "%u ACTIVITIES SELECTED",
        count_selected_activities(
            state.today.activity_tags));

    draw_centered(
        canvas,
        637,
        count_text,
        2);

    draw_centered(
        canvas,
        663,
        "LITTLE MOMENTS MATTER.",
        2,
        kGray);

    draw_button(
        canvas,
        kActivitiesDoneRect,
        "BACK TO TODAY",
        true,
        3);

    draw_centered(
        canvas,
        770,
        "UAGU! MAKE TODAY YOUR OWN.",
        2,
        kGray);
}

// ======================================================
// HISTORY PAGE
// Temporary interface for MT-04.
// Full calendar will be implemented in MT-05.
// ======================================================

void mood_tracker_page_render_history(
    Canvas &canvas,
    const MoodTrackerState &state,
    const MoodTrackerHistory &history)
{
    (void)state;

    begin_page(canvas);

    draw_header(
        canvas,
        "MOOD HISTORY");

    draw_centered(
        canvas,
        200,
        "YOUR LITTLE JOURNEY",
        3);

    char count_text[40] = {};

    std::snprintf(
        count_text,
        sizeof(count_text),
        "%u DAYS RECORDED",
        static_cast<unsigned>(history.count));

    draw_centered(
        canvas,
        260,
        count_text,
        3);

    draw_centered(
        canvas,
        340,
        "EVERY DAY TELLS A STORY.",
        2);

    draw_centered(
        canvas,
        380,
        "CALENDAR COMING SOON.",
        2,
        kGray);

    draw_navigation(
        canvas,
        MoodTrackerPage::History);
}

// ======================================================
// INSIGHTS PAGE
// Temporary interface for MT-04.
// Full charts will be implemented in MT-05.
// ======================================================

void mood_tracker_page_render_insights(
    Canvas &canvas,
    const MoodTrackerState &state,
    const MoodTrackerHistory &history)
{
    begin_page(canvas);

    draw_header(
        canvas,
        "YOUR INSIGHTS");

    const MoodStatistics statistics =
        mood_tracker_storage_statistics(
            history,
            state.today.date_key,
            state.period);

    char value[40] = {};

    draw_centered(
        canvas,
        145,
        "AVERAGE MOOD",
        3);

    if (statistics.recorded_days > 0U) {

        std::snprintf(
            value,
            sizeof(value),
            "%.1f / 5",
            static_cast<double>(
                statistics.average_mood));

    } else {

        std::snprintf(
            value,
            sizeof(value),
            "NO DATA YET");
    }

    draw_centered(
        canvas,
        200,
        value,
        5);

    draw_centered(
        canvas,
        300,
        "DAYS RECORDED",
        3);

    std::snprintf(
        value,
        sizeof(value),
        "%u",
        static_cast<unsigned>(
            statistics.recorded_days));

    draw_centered(
        canvas,
        355,
        value,
        5);

    draw_centered(
        canvas,
        460,
        "GROW AT YOUR OWN PACE.",
        2);

    draw_centered(
        canvas,
        500,
        "MORE INSIGHTS COMING SOON.",
        2,
        kGray);

    draw_navigation(
        canvas,
        MoodTrackerPage::Insights);
}

// ======================================================
// MAIN PAGE DISPATCHER
// ======================================================

void mood_tracker_page_render(
    Canvas &canvas,
    const MoodTrackerState &state,
    const MoodTrackerHistory &history)
{
    switch (state.page) {

    case MoodTrackerPage::Today:

        mood_tracker_page_render_today(
            canvas,
            state);

        break;

    case MoodTrackerPage::HolisticCheckIn:

        mood_tracker_page_render_holistic(
            canvas,
            state);

        break;

    case MoodTrackerPage::Activities:

        mood_tracker_page_render_activities(
            canvas,
            state);

        break;

    case MoodTrackerPage::History:

        mood_tracker_page_render_history(
            canvas,
            state,
            history);

        break;

    case MoodTrackerPage::Insights:

        mood_tracker_page_render_insights(
            canvas,
            state,
            history);

        break;
    }
}

// ======================================================
// TOUCH INPUT DISPATCHER
// ======================================================

MoodTrackerAction mood_tracker_page_action_at(
    MoodTrackerPage page,
    int x,
    int y)
{
    if (x < 0 ||
        y < 0 ||
        x >= kScreenWidth ||
        y >= kScreenHeight) {

        return MoodTrackerAction::None;
    }

    if (kBackRect.contains(x, y)) {

        return MoodTrackerAction::Back;
    }

    MoodTrackerAction action =
        MoodTrackerAction::None;

    switch (page) {

    // --------------------------------------------------
    // TODAY
    // --------------------------------------------------

    case MoodTrackerPage::Today:

        action = action_in_rects(
            kMoodRects,
            kMoodActions,
            5U,
            x, y);

        if (action != MoodTrackerAction::None) {
            return action;
        }

        action = action_in_rects(
            kEnergyRects,
            kEnergyActions,
            3U,
            x, y);

        if (action != MoodTrackerAction::None) {
            return action;
        }

        if (kEnergyClearRect.contains(x, y)) {

            return MoodTrackerAction::EnergyClear;
        }

        if (kHolisticRect.contains(x, y)) {

            return MoodTrackerAction::OpenHolistic;
        }

        if (kActivitiesRect.contains(x, y)) {

            return MoodTrackerAction::OpenActivities;
        }

        if (kSaveRect.contains(x, y)) {

            return MoodTrackerAction::Save;
        }

        return navigation_action(x, y);

    // --------------------------------------------------
    // HOLISTIC CHECK-IN
    // --------------------------------------------------

    case MoodTrackerPage::HolisticCheckIn:

        action = action_in_rects(
            kClarityRects,
            kClarityActions,
            3U,
            x, y);

        if (action != MoodTrackerAction::None) {
            return action;
        }

        action = action_in_rects(
            kPeaceRects,
            kPeaceActions,
            3U,
            x, y);

        if (action != MoodTrackerAction::None) {
            return action;
        }

        action = action_in_rects(
            kSleepRects,
            kSleepActions,
            3U,
            x, y);

        if (action != MoodTrackerAction::None) {
            return action;
        }

        if (kClaritySkipRect.contains(x, y)) {

            return MoodTrackerAction::ClaritySkip;
        }

        if (kPeaceSkipRect.contains(x, y)) {

            return MoodTrackerAction::PeaceSkip;
        }

        if (kSleepSkipRect.contains(x, y)) {

            return MoodTrackerAction::SleepSkip;
        }

        if (kHolisticActivitiesRect.contains(x, y)) {

            return MoodTrackerAction::OpenActivities;
        }

        if (kHolisticDoneRect.contains(x, y)) {

            return MoodTrackerAction::OpenToday;
        }

        break;

    // --------------------------------------------------
    // ACTIVITIES
    // --------------------------------------------------

    case MoodTrackerPage::Activities:

        action = action_in_rects(
            kActivityRects,
            kActivityActions,
            12U,
            x, y);

        if (action != MoodTrackerAction::None) {
            return action;
        }

        if (kActivitiesDoneRect.contains(x, y)) {

            return MoodTrackerAction::OpenToday;
        }

        break;

    // --------------------------------------------------
    // HISTORY
    // --------------------------------------------------

    case MoodTrackerPage::History:

        return navigation_action(x, y);

    // --------------------------------------------------
    // INSIGHTS
    // --------------------------------------------------

    case MoodTrackerPage::Insights:

        return navigation_action(x, y);
    }

    return MoodTrackerAction::None;
}

// ======================================================
// MAP TOUCH ACTION TO MOOD
// ======================================================

bool mood_tracker_action_mood(
    MoodTrackerAction action,
    MoodLevel &mood)
{
    return map_action(
        action,
        kMoodActions,
        kMoodValues,
        5U,
        mood);
}

// ======================================================
// MAP TOUCH ACTION TO ENERGY
// ======================================================

bool mood_tracker_action_energy(
    MoodTrackerAction action,
    EnergyLevel &energy)
{
    if (action == MoodTrackerAction::EnergyClear) {

        energy = EnergyLevel::NotRecorded;

        return true;
    }

    return map_action(
        action,
        kEnergyActions,
        kEnergyValues,
        3U,
        energy);
}

// ======================================================
// MAP TOUCH ACTION TO MENTAL CLARITY
// ======================================================

bool mood_tracker_action_clarity(
    MoodTrackerAction action,
    MentalClarity &clarity)
{
    if (action == MoodTrackerAction::ClaritySkip) {

        clarity = MentalClarity::NotRecorded;

        return true;
    }

    return map_action(
        action,
        kClarityActions,
        kClarityValues,
        3U,
        clarity);
}

// ======================================================
// MAP TOUCH ACTION TO INNER PEACE
// ======================================================

bool mood_tracker_action_peace(
    MoodTrackerAction action,
    InnerPeace &peace)
{
    if (action == MoodTrackerAction::PeaceSkip) {

        peace = InnerPeace::NotRecorded;

        return true;
    }

    return map_action(
        action,
        kPeaceActions,
        kPeaceValues,
        3U,
        peace);
}

// ======================================================
// MAP TOUCH ACTION TO SLEEP QUALITY
// ======================================================

bool mood_tracker_action_sleep(
    MoodTrackerAction action,
    SleepQuality &quality)
{
    if (action == MoodTrackerAction::SleepSkip) {

        quality = SleepQuality::NotRecorded;

        return true;
    }

    return map_action(
        action,
        kSleepActions,
        kSleepValues,
        3U,
        quality);
}

// ======================================================
// MAP TOUCH ACTION TO ACTIVITY
// ======================================================

bool mood_tracker_action_activity(
    MoodTrackerAction action,
    MoodActivity &activity)
{
    return map_action(
        action,
        kActivityActions,
        kActivityValues,
        12U,
        activity);
}

// ======================================================
// MAP TOUCH ACTION TO STATISTICS PERIOD
// ======================================================

bool mood_tracker_action_period(
    MoodTrackerAction action,
    MoodTrackerPeriod &period)
{
    return map_action(
        action,
        kPeriodActions,
        kPeriodValues,
        4U,
        period);
}
