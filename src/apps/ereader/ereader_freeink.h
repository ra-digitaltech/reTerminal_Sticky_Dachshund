#pragma once

#include <memory>

#include "ereader_engine.h"

// File-backed, text-first EPUB/TXT reader. The callback can interrupt file I/O.
class EreaderFreeInk final : public EreaderEngine {
public:
    EreaderFreeInk(const uint8_t *font, size_t font_size, bool (*can_read)() = nullptr);
    ~EreaderFreeInk() override;

    bool open(std::string_view path, EreaderFormat format) override;
    bool render_page(Canvas &canvas, EreaderLocation location) override;
    EreaderTurn turn_page(Canvas &canvas, int direction) override;
    void close() override;

private:
    struct Session;
    std::unique_ptr<Session> session_;
    const uint8_t *font_;
    size_t font_size_;
    bool (*can_read_)();
};
