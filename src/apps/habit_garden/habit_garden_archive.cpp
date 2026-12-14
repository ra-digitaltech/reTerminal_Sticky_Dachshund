#include "habit_garden_archive.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>
#include <new>
#include <unistd.h>

#include "esp_partition.h"
#include "esp_spiffs.h"

namespace {
constexpr char kMount[] = "/garden";
constexpr char kPartition[] = "assets";
constexpr char kPending[] = "/garden/habit-pending";
constexpr uint32_t kFormatVersion = 1;

struct HarvestRecord {
    uint32_t version = kFormatVersion;
    HabitGardenHarvest harvest{};
};

bool partition_is_blank()
{
    const auto *partition = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
        ESP_PARTITION_SUBTYPE_DATA_SPIFFS, kPartition);
    constexpr size_t kBlock = 4096;
    auto buffer = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[kBlock]);
    if (!partition || !buffer) {
        return false;
    }
    for (size_t offset = 0; offset < partition->size; offset += kBlock) {
        const size_t count = std::min<size_t>(kBlock, partition->size - offset);
        if (esp_partition_read(partition, offset, buffer.get(), count) != ESP_OK ||
            !std::all_of(buffer.get(), buffer.get() + count, [](uint8_t b) { return b == 0xff; })) {
            return false;
        }
    }
    return true;
}

bool mount(bool create)
{
    if (esp_spiffs_mounted(kPartition)) {
        return true;
    }
    esp_vfs_spiffs_conf_t config{};
    config.base_path = kMount;
    config.partition_label = kPartition;
    config.max_files = 2;
    // Never format an existing filesystem or an assets partition with unknown contents.
    esp_err_t result = esp_vfs_spiffs_register(&config);
    if (result == ESP_OK) {
        return true;
    }
    if (create && result == ESP_FAIL && partition_is_blank()) {
        config.format_if_mount_failed = true;
        return esp_vfs_spiffs_register(&config) == ESP_OK;
    }
    return false;
}

void archive_path(char (&path)[32], uint32_t month)
{
    std::snprintf(path, sizeof(path), "/garden/habit-%06lu", static_cast<unsigned long>(month));
}
}

bool habit_garden_archive_store(const HabitGardenHarvest &harvest)
{
    if (!habit_garden_valid_harvest(harvest) || !mount(true)) {
        return false;
    }
    FILE *file = std::fopen(kPending, "wb");
    if (!file) {
        return false;
    }
    const HarvestRecord record{kFormatVersion, harvest};
    const bool written = std::fwrite(&record, sizeof(record), 1, file) == 1 &&
                         std::fflush(file) == 0 && fsync(fileno(file)) == 0;
    const bool closed = std::fclose(file) == 0;
    if (!written || !closed) {
        std::remove(kPending);
        return false;
    }

    char path[32];
    archive_path(path, harvest.month);
    // This month is still pending in NVS. A previous interrupted attempt can be replaced.
    std::remove(path);
    if (std::rename(kPending, path) == 0) {
        return true;
    }
    std::remove(kPending);
    return false;
}

bool habit_garden_archive_load(const HabitGardenBouquet &bouquet, HabitGardenHarvest &harvest)
{
    if (bouquet.achieved == 0) {
        harvest = {};
        return true;
    }
    if (!mount(false)) {
        return false;
    }
    char path[32];
    archive_path(path, bouquet.month);
    FILE *file = std::fopen(path, "rb");
    if (!file) {
        return false;
    }
    HarvestRecord record;
    const bool read = std::fread(&record, sizeof(record), 1, file) == 1 &&
                      std::fgetc(file) == EOF && !std::ferror(file);
    std::fclose(file);
    if (!read || record.version != kFormatVersion || record.harvest.month != bouquet.month ||
        record.harvest.count != bouquet.achieved || !habit_garden_valid_harvest(record.harvest)) {
        return false;
    }
    harvest = record.harvest;
    return true;
}

void habit_garden_archive_remove(uint32_t month)
{
    if (mount(false)) {
        char path[32];
        archive_path(path, month);
        std::remove(path);
    }
}
