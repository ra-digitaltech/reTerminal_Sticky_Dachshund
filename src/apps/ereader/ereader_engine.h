#pragma once

#include <string_view>

#include "ereader_library.h"
#include "ereader_state.h"

class Canvas;

enum class EreaderTurn { Changed, Boundary, Error };

// Adapter boundary for a decoder and paginator. The caller owns the display.
class EreaderEngine {
public:
    virtual ~EreaderEngine();

    // The path is borrowed for this call. Failed opens release partial resources.
    virtual bool open(std::string_view path, EreaderFormat format) = 0;
    virtual bool render_page(Canvas &canvas, EreaderLocation location) = 0;
    virtual EreaderTurn turn_page(Canvas &, int) { return EreaderTurn::Boundary; }
    virtual void close() = 0;
};
