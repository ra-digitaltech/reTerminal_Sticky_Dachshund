#pragma once

#include <cstdint>

enum class EreaderView { Library, Reading, Error };

// Book-relative content anchor. Page numbers can change after reflow.
struct EreaderLocation {
    uint32_t section = 0;
    uint32_t offset = 0;
};

struct EreaderState {
    EreaderView view = EreaderView::Library;
    EreaderLocation location;

    void show_library();
    void show_book(EreaderLocation start);
    void show_error();
};
