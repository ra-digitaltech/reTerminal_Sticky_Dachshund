#include "ereader_pages.h"

#include "canvas.h"

#include <cstdio>

void ereader_render_status(Canvas &canvas, EreaderView view)
{
    canvas.clear(GrayLevel::White);
    canvas.draw_text(24, 24, "MY LITTLE LIBRARY", 3);
    if (view == EreaderView::Error) {
        canvas.draw_text(24, 80, "COULD NOT READ THIS BOOK", 2);
        canvas.draw_text(24, 112, "CHECK THE FILE AND CARD.", 2);
        canvas.draw_text(24, canvas.height() - 42, "TAP HERE FOR LIBRARY", 2);
    }
}

void ereader_render_controls(Canvas &canvas, int section, int page)
{
    canvas.draw_text(24, 19, "< LIBRARY", 2);
    const int footer = canvas.height() - kEreaderFooterHeight;
    canvas.draw_line(24, footer, canvas.width() - 24, footer);
    canvas.draw_text(24, footer + 20, "< PREV", 2);
    canvas.draw_text(canvas.width() - 96, footer + 20, "NEXT >", 2);
    char position[36];
    std::snprintf(position, sizeof(position), "SECTION %d  PAGE %d", section, page);
    int length = 0;
    while (position[length] != '\0') {
        ++length;
    }
    canvas.draw_text((canvas.width() - 12 * length) / 2, footer + 20, position, 2);
}
