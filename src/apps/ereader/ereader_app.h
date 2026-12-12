#pragma once

#include "ereader_engine.h"
#include "ereader_storage.h"

// Coordinates a single reading session with borrowed backends.
class EreaderApp {
public:
    EreaderApp(EreaderEngine &engine, EreaderStorage &storage);
    ~EreaderApp();
    EreaderApp(const EreaderApp &) = delete;
    EreaderApp &operator=(const EreaderApp &) = delete;

    bool open_book(const EreaderBook &book);
    void render(Canvas &canvas);
    bool turn_page(Canvas &canvas, int direction);
    void return_to_library();
    const EreaderState &state() const { return state_; }

private:
    EreaderEngine &engine_;
    EreaderStorage &storage_;
    EreaderState state_;
};
