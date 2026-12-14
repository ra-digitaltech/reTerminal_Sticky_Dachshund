#include "habit_garden_app.h"

#include "app_log.h"
#include "canvas.h"
#include "esp_timer.h"
#include "habit_garden_archive.h"
#include "habit_garden_pages.h"
#include "habit_garden_record.h"
#include "mood_tracker_state.h"
#include "nvs.h"
#include "sticky_app_lifecycle.h"
#include "sticky_display.h"
#include "sticky_rtc.h"
#include "sticky_touch.h"

namespace {
constexpr char kTag[] = "sticky_garden";
constexpr char kNamespace[] = "sticky_garden";
constexpr char kRecord[] = "garden";
constexpr int64_t kClockIntervalUs = 60LL * 1000 * 1000;

TaskHandle_t s_task = nullptr;
Canvas *s_canvas = nullptr;
StickyAppLifecycle s_lifecycle;
HabitGardenState s_garden;
HabitGardenUi s_ui;
HabitGardenHarvest s_achievements;
uint32_t s_today = 0;
const char *s_notice = nullptr;
bool s_storage_usable = false;

esp_err_t load()
{
    nvs_handle_t handle;
    esp_err_t result = nvs_open(kNamespace, NVS_READONLY, &handle);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (result != ESP_OK) {
        return result;
    }

    std::array<uint8_t, sizeof(HabitGardenRecord)> record{};
    size_t bytes = record.size();
    result = nvs_get_blob(handle, kRecord, record.data(), &bytes);
    nvs_close(handle);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (result != ESP_OK) {
        return result;
    }
    return habit_garden_decode_record(record.data(), bytes, s_garden)
               ? ESP_OK : ESP_ERR_INVALID_STATE;
}

bool save(const HabitGardenState &garden, const HabitGardenHarvest *harvest = nullptr)
{
    if (!s_storage_usable) {
        s_notice = "Saved garden unavailable.";
        return false;
    }

    if (harvest && harvest->count && !habit_garden_archive_store(*harvest)) {
        s_notice = "Bouquet storage unavailable.";
        return false;
    }

    nvs_handle_t handle;
    esp_err_t result = nvs_open(kNamespace, NVS_READWRITE, &handle);
    if (result == ESP_OK) {
        const HabitGardenRecord record{kHabitGardenRecordVersion, garden};
        result = nvs_set_blob(handle, kRecord, &record, sizeof(record));
        if (result == ESP_OK) {
            result = nvs_commit(handle);
        }
        nvs_close(handle);
    }
    if (result != ESP_OK) {
        STICKY_LOGE(kTag, "save=%s", esp_err_to_name(result));
        s_notice = "Could not save. Try again.";
        return false;
    }

    if (s_garden.bouquet_count == s_garden.bouquets.size() &&
        s_garden.bouquets.back().month != garden.bouquets.back().month &&
        s_garden.bouquets.back().achieved) {
        habit_garden_archive_remove(s_garden.bouquets.back().month);
    }
    s_garden = garden;
    return true;
}

uint32_t read_today()
{
    StickyRtcDateTime date{};
    if (sticky_rtc_read(date) != ESP_OK) {
        return 0;
    }
    const uint32_t day = date.year * 10000U + date.month * 100U + date.day;
    return mood_tracker_is_valid_date(day) ? day : 0U;
}

bool synchronize_date()
{
    if (habit_garden_is_test_page(s_ui.page)) {
        return false;
    }
    const uint32_t previous = s_today;
    s_today = read_today();
    if (s_today / 100U > s_garden.current.month && s_garden.current.month && s_storage_usable) {
        HabitGardenState candidate = s_garden;
        HabitGardenHarvest harvest;
        habit_garden_advance_month(candidate, s_today, &harvest);
        const bool collected = candidate.bouquets[0].month != s_garden.bouquets[0].month;
        if (save(candidate, &harvest) && collected) {
            s_ui.bouquet = 0;
            if (s_ui.page == HabitGardenPage::Edit || s_ui.page == HabitGardenPage::ConfirmDelete) {
                s_ui.page = HabitGardenPage::Garden;
            } else if (s_ui.page == HabitGardenPage::Achievements) {
                s_ui.page = HabitGardenPage::Bouquets;
            }
            s_notice = "New bouquet harvested!";
        }
        return true;
    }
    return previous != s_today;
}

void render()
{
    const char *notice = s_notice;
    if (!s_storage_usable) {
        notice = "Saved garden unavailable.";
    } else if (!notice && !s_today && s_ui.page == HabitGardenPage::Today) {
        notice = "Device date unavailable.";
    }
    habit_garden_render(*s_canvas, s_garden, s_ui, s_today, notice, &s_achievements);
    if ((s_ui.page == HabitGardenPage::Bouquets && s_garden.bouquet_count > 0) ||
        s_ui.page == HabitGardenPage::TestBouquet) {
        sticky_display_refresh();
    } else {
        sticky_display_refresh_monochrome();
    }
    sticky_touch_clear_press();
}

bool process_touch(const StickyTouchPress &press)
{
    int x = 0;
    int y = 0;
    s_canvas->physical_to_logical(press.x, press.y, x, y);
    const auto action = habit_garden_press(s_ui, s_garden, s_canvas->width(), s_canvas->height(), x, y);
    if (action == HabitGardenAction::None) {
        return false;
    }
    s_notice = nullptr;

    if (action == HabitGardenAction::Save || action == HabitGardenAction::Delete) {
        const auto page = s_ui.page;
        synchronize_date();
        if (s_ui.page != page || (s_today && s_garden.current.month && s_today / 100U > s_garden.current.month)) {
            return true;
        }
        HabitGardenState candidate = s_garden;
        const bool editing = page == HabitGardenPage::Edit;
        const bool removing = action == HabitGardenAction::Delete;
        const bool changed = removing ? habit_garden_delete(candidate, s_ui.habit)
             : editing ? habit_garden_edit(candidate, s_ui.habit, s_ui.name.data(), s_ui.bloom_days, s_ui.plant)
                       : habit_garden_plant(candidate, s_ui.name.data(), s_ui.bloom_days, s_ui.plant);
        if (!changed) {
            s_notice = removing ? "Habit already removed." : "Enter a unique habit name.";
        } else if (save(candidate)) {
            s_ui.page = editing || removing ? HabitGardenPage::Garden : HabitGardenPage::Today;
            if (!editing && !removing) {
                s_ui.habit_page = (s_garden.count - 1) / kHabitGardenHabitsPerPage;
            }
        }
    } else if (action == HabitGardenAction::CheckIn) {
        s_today = read_today();
        HabitGardenState candidate = s_garden;
        HabitGardenHarvest harvest;
        switch (habit_garden_check_in(candidate, s_ui.habit, s_today, &harvest)) {
        case HabitGardenCheckIn::Recorded: {
            const bool harvested = candidate.bouquets[0].month != s_garden.bouquets[0].month;
            if (save(candidate, &harvest) && harvested) {
                s_ui.bouquet = 0;
                s_notice = "New bouquet harvested!";
            }
            break;
        }
        case HabitGardenCheckIn::AlreadyRecorded:
        case HabitGardenCheckIn::AlreadyComplete:
            return true;
        case HabitGardenCheckIn::InvalidDate:
            s_notice = "Device date unavailable.";
            break;
        case HabitGardenCheckIn::DateBeforeLastCheckIn:
            s_notice = "Device date is behind your garden.";
            break;
        case HabitGardenCheckIn::InvalidHabit:
            return false;
        }
    } else if (action == HabitGardenAction::OpenBouquet) {
        s_achievements = {};
        if (!habit_garden_archive_load(s_garden.bouquets[s_ui.bouquet], s_achievements)) {
            s_notice = "Could not read the achieved habits.";
        }
        s_ui.page = HabitGardenPage::Achievements;
        s_ui.achievement_page = 0;
        s_ui.achievement_count = s_achievements.count;
    }
    return true;
}

void garden_task(void *)
{
    const auto loaded = load();
    s_storage_usable = loaded == ESP_OK;
    if (!s_storage_usable) {
        STICKY_LOGE(kTag, "load=%s", esp_err_to_name(loaded));
    }
    synchronize_date();
    render();
    int64_t next_clock = esp_timer_get_time() + kClockIntervalUs;

    while (true) {
        bool redraw = false;
        if (sticky_app_lifecycle_checkpoint(s_lifecycle)) {
            sticky_touch_clear_press();
            s_notice = nullptr;
            synchronize_date();
            redraw = true;
        }
        const int64_t now = esp_timer_get_time();
        if (now >= next_clock) {
            redraw = synchronize_date() || redraw;
            next_clock = now + kClockIntervalUs;
        }
        StickyTouchPress press{};
        if (sticky_touch_take_press(press)) {
            redraw = process_touch(press) || redraw;
        }
        if (redraw) {
            render();
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }
}
}

esp_err_t habit_garden_app_start(Canvas &canvas)
{
    app_log_register_tag(kTag);
    s_canvas = &canvas;
    return xTaskCreate(garden_task, "habit_garden", 12288, nullptr, 3, &s_task) == pdPASS
               ? ESP_OK : ESP_ERR_NO_MEM;
}

esp_err_t habit_garden_app_pause()
{
    return sticky_app_lifecycle_pause(s_lifecycle, s_task);
}

esp_err_t habit_garden_app_resume()
{
    sticky_app_lifecycle_resume(s_lifecycle);
    return ESP_OK;
}
