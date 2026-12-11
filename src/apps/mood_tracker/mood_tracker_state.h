
#pragma once

#include <cstdint>
#include <cstddef>

// ======================================================
// FLORZINHA MOOD TRACKER
// Data Model V1.0
// ======================================================

// Daily emotional wellbeing

enum class MoodLevel : uint8_t {
    NotRecorded = 0,
    Difficult = 1,
    Low = 2,
    Okay = 3,
    Good = 4,
    Amazing = 5
};

// Physical energy

enum class EnergyLevel : uint8_t {
    NotRecorded = 0,
    Low = 1,
    Balanced = 2,
    High = 3
};

// Mental clarity

enum class MentalClarity : uint8_t {
    NotRecorded = 0,
    Cloudy = 1,
    Normal = 2,
    Clear = 3
};

// Inner peace

enum class InnerPeace : uint8_t {
    NotRecorded = 0,
    Restless = 1,
    Balanced = 2,
    Calm = 3
};

// Sleep quality

enum class SleepQuality : uint8_t {
    NotRecorded = 0,
    Poor = 1,
    Okay = 2,
    Restful = 3
};

// Optional daily activity tags
// Multiple tags can be selected simultaneously.

enum class MoodActivity : uint16_t {
    None          = 0,
    Work          = 1U << 0,
    Exercise      = 1U << 1,
    Nature        = 1U << 2,
    Meditation    = 1U << 3,
    Family        = 1U << 4,
    Friends       = 1U << 5,
    Creativity    = 1U << 6,
    Music         = 1U << 7,
    Relaxation    = 1U << 8,
    Travel        = 1U << 9,
    SelfCare      = 1U << 10,
    Spirituality  = 1U << 11
};

// ======================================================
// DAILY MOOD RECORD
// One editable record per calendar day.
// ======================================================

struct MoodEntry {

    // Calendar date in YYYYMMDD format.
    // Example: 20261211
    uint32_t date_key = 0U;

    MoodLevel mood = MoodLevel::NotRecorded;

    EnergyLevel energy = EnergyLevel::NotRecorded;

    MentalClarity mental_clarity =
        MentalClarity::NotRecorded;

    InnerPeace inner_peace =
        InnerPeace::NotRecorded;

    SleepQuality sleep_quality =
        SleepQuality::NotRecorded;

    uint8_t flags = 0U;

    uint16_t activity_tags = 0U;
};

// ======================================================
// APPLICATION PAGES
// ======================================================

enum class MoodTrackerPage : uint8_t {
    Today,
    HolisticCheckIn,
    Activities,
    History,
    Insights
};

// ======================================================
// STATISTICS PERIOD
// ======================================================

enum class MoodTrackerPeriod : uint8_t {
    Week,
    Month,
    Year,
    AllTime
};

// ======================================================
// APPLICATION STATE
// ======================================================

struct MoodTrackerState {

    MoodTrackerPage page =
        MoodTrackerPage::Today;

    MoodTrackerPeriod period =
        MoodTrackerPeriod::Week;

    MoodEntry today = {};

    uint16_t selected_year = 0U;

    uint8_t selected_month = 0U;

    bool saved_today = false;

    bool has_unsaved_changes = false;

    bool storage_error = false;
};

// ======================================================
// CALCULATED MOOD STATISTICS
// ======================================================

struct MoodStatistics {

    uint32_t recorded_days = 0U;

    uint32_t current_streak = 0U;

    uint32_t longest_streak = 0U;

    float average_mood = 0.0F;

    float average_energy = 0.0F;

    float average_mental_clarity = 0.0F;

    float average_inner_peace = 0.0F;

    float average_sleep_quality = 0.0F;

    // Index 0 is unused.
    // Indexes 1-5 represent the five mood levels.
    uint32_t mood_distribution[6] = {};
};
