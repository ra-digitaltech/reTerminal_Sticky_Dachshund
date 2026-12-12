#include "ereader_device.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <dirent.h>

#include "app_log.h"
#include "canvas.h"
#include "driver/gpio.h"
#include "driver/sdspi_host.h"
#include "ereader_app.h"
#include "ereader_freeink.h"
#include "ereader_pages.h"
#include "esp_vfs_fat.h"
#include "pin_config.h"
#include "sticky_app_lifecycle.h"
#include "sticky_display.h"
#include "sticky_touch.h"

namespace {
constexpr char kTag[] = "sticky_ereader";
constexpr char kMount[] = "/reader";
constexpr char kBooks[] = "/reader/books";
constexpr size_t kMaxBooks = 7;
constexpr size_t kMaxEntriesToScan = 128;
extern const uint8_t kFontStart[] asm("sticky_ereader_font_start");
extern const uint8_t kFontEnd[] asm("sticky_ereader_font_end");

Canvas *s_canvas = nullptr;
TaskHandle_t s_task = nullptr;
StickyAppLifecycle s_lifecycle;
sdmmc_card_t *s_card = nullptr;
std::array<std::array<char, 256>, kMaxBooks> s_books{};
size_t s_book_count = 0;
const char *s_hint = nullptr;

bool card_inserted()
{
    return gpio_get_level(static_cast<gpio_num_t>(PIN_SD_DETECT)) == 0;
}

bool can_read()
{
    return card_inserted() && !s_lifecycle.pause_requested.load();
}

class SessionStorage final : public EreaderStorage {
public:
    std::optional<EreaderLocation> load_position(std::string_view) override
    {
        return std::nullopt;
    }
};

void restore_sd_idle()
{
    const auto pin = static_cast<gpio_num_t>(PIN_SD_CS);
    gpio_set_level(pin, 1);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
}

void unmount_card()
{
    if (s_card) {
        const auto result = esp_vfs_fat_sdcard_unmount(kMount, s_card);
        if (result != ESP_OK) {
            STICKY_LOGE(kTag, "sd=unmount error=%s", esp_err_to_name(result));
        }
        s_card = nullptr;
        restore_sd_idle();
    }
}

void scan_library()
{
    s_book_count = 0;
    s_hint = nullptr;
    if (!card_inserted()) {
        s_hint = "INSERT A FAT32 MICROSD.";
        return;
    }
    if (!s_card) {
        sdmmc_host_t host = SDSPI_HOST_DEFAULT();
        host.slot = SPI2_HOST;
        host.max_freq_khz = 4000;
        sdspi_device_config_t device = SDSPI_DEVICE_CONFIG_DEFAULT();
        device.host_id = SPI2_HOST;
        device.gpio_cs = static_cast<gpio_num_t>(PIN_SD_CS);
        esp_vfs_fat_mount_config_t config = {};
        config.format_if_mount_failed = false;
        config.max_files = 2;
        const auto result = esp_vfs_fat_sdspi_mount(kMount, &host, &device, &config, &s_card);
        if (result != ESP_OK) {
            restore_sd_idle();
            STICKY_LOGE(kTag, "sd=mount error=%s", esp_err_to_name(result));
            s_hint = "COULD NOT MOUNT MICROSD.";
            return;
        }
    }

    DIR *dir = opendir(kBooks);
    if (dir) {
        for (size_t scanned = 0;
             scanned < kMaxEntriesToScan && s_book_count < kMaxBooks && can_read();
             ++scanned) {
            const auto *entry = readdir(dir);
            if (!entry) {
                break;
            }
            if (entry->d_type != DT_REG ||
                ereader_book_format(entry->d_name) == EreaderFormat::Unsupported) {
                continue;
            }
            auto &name = s_books[s_book_count++];
            std::snprintf(name.data(), name.size(), "%s", entry->d_name);
        }
        closedir(dir);
    }
    if (s_book_count == 0) {
        s_hint = "ADD EPUB OR TXT TO /books.";
    }
}

void render_library()
{
    auto &canvas = *s_canvas;
    ereader_render_status(canvas, EreaderView::Library);
    if (s_hint) {
        canvas.draw_text(24, kEreaderListTop, s_hint, 2);
    }
    for (size_t i = 0; i < s_book_count; ++i) {
        const int y = kEreaderListTop + kEreaderRowHeight * i;
        char label[64] = {};
        const auto &name = s_books[i];
        const size_t max_chars = std::min<size_t>(sizeof(label) - 1, (canvas.width() - 72) / 12);
        const size_t count = std::min(max_chars, std::strlen(name.data()));
        for (size_t j = 0; j < count; ++j) {
            const auto c = static_cast<unsigned char>(name[j]);
            label[j] = c >= 32 && c <= 126 ? name[j] : '?';
        }
        if (count < std::strlen(name.data())) {
            std::memcpy(label + count - 3, "...", 3);
        }
        canvas.draw_rect(24, y, canvas.width() - 48, kEreaderRowHeight - 4);
        canvas.draw_text(36, y + 11, label, 2);
    }
    canvas.draw_text(24, canvas.height() - 40, "RESCAN MICROSD", 2);
}

bool handle_touch(EreaderApp &reader, const StickyTouchPress &press)
{
    auto &canvas = *s_canvas;
    int x = 0;
    int y = 0;
    canvas.physical_to_logical(press.x, press.y, x, y);
    const bool footer = y >= canvas.height() - kEreaderFooterHeight;
    switch (reader.state().view) {
    case EreaderView::Library: {
        if (footer) {
            unmount_card();
            scan_library();
            render_library();
            return true;
        }
        if (x < 24 || x >= canvas.width() - 24 || y < kEreaderListTop) {
            return false;
        }
        const size_t row = (y - kEreaderListTop) / kEreaderRowHeight;
        if (row >= s_book_count) {
            return false;
        }
        char book_path[sizeof(kBooks) + 256];
        std::snprintf(book_path, sizeof(book_path), "%s/%s", kBooks, s_books[row].data());
        reader.open_book({book_path, book_path});
        reader.render(canvas);
        return true;
    }
    case EreaderView::Reading:
        if (y < kEreaderBackHeight && x < 160) {
            reader.return_to_library();
            render_library();
            return true;
        }
        if (footer && (x < 120 || x >= canvas.width() - 120)) {
            return reader.turn_page(canvas, x < 120 ? -1 : 1);
        }
        return false;
    case EreaderView::Error:
        if (footer) {
            reader.return_to_library();
            render_library();
            return true;
        }
        return false;
    }
    return false;
}

void refresh()
{
    if (!s_lifecycle.pause_requested.load()) {
        sticky_display_refresh_monochrome();
        sticky_touch_clear_press();
    }
}

void app_task(void *)
{
    const size_t font_size = reinterpret_cast<uintptr_t>(kFontEnd) -
                             reinterpret_cast<uintptr_t>(kFontStart);
    EreaderFreeInk engine(kFontStart, font_size, can_read);
    SessionStorage storage;
    EreaderApp reader(engine, storage);
    bool inserted = card_inserted();
    scan_library();
    render_library();
    refresh();

    while (true) {
        if (s_lifecycle.pause_requested.load()) {
            reader.return_to_library();
            unmount_card();
            sticky_app_lifecycle_checkpoint(s_lifecycle);
            inserted = card_inserted();
            scan_library();
            render_library();
            refresh();
        }

        const bool current = card_inserted();
        if (current != inserted) {
            inserted = current;
            reader.return_to_library();
            unmount_card();
            scan_library();
            render_library();
            refresh();
        }

        StickyTouchPress press = {};
        if (sticky_touch_take_press(press) && handle_touch(reader, press)) {
            refresh();
        }
        vTaskDelay(pdMS_TO_TICKS(40));
    }
}
}  // namespace

esp_err_t ereader_device_start(Canvas &canvas)
{
    app_log_register_tag(kTag);
    s_canvas = &canvas;
    return xTaskCreate(app_task, "ereader", 16 * 1024, nullptr, 3, &s_task) == pdPASS
               ? ESP_OK
               : ESP_ERR_NO_MEM;
}

esp_err_t ereader_device_pause()
{
    return sticky_app_lifecycle_pause(s_lifecycle, s_task);
}

esp_err_t ereader_device_resume()
{
    sticky_app_lifecycle_resume(s_lifecycle);
    return ESP_OK;
}
