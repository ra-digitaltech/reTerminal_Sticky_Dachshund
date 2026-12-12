#pragma once

#include "ereader_state.h"

class Canvas;

constexpr int kEreaderListTop = 78;
constexpr int kEreaderRowHeight = 42;
constexpr int kEreaderFooterHeight = 60;
constexpr int kEreaderBackHeight = 52;

void ereader_render_controls(Canvas &canvas, int section, int page);
void ereader_render_status(Canvas &canvas, EreaderView view);
