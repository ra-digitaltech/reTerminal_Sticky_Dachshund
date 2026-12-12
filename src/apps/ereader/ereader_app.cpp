#include "ereader_app.h"

#include "ereader_pages.h"

EreaderApp::EreaderApp(EreaderEngine &engine, EreaderStorage &storage)
    : engine_(engine), storage_(storage)
{
}

EreaderApp::~EreaderApp()
{
    return_to_library();
}

bool EreaderApp::open_book(const EreaderBook &book)
{
    return_to_library();
    const auto format = ereader_book_format(book.path);
    if (book.id.empty() || format == EreaderFormat::Unsupported ||
        !engine_.open(book.path, format)) {
        state_.show_error();
        return false;
    }

    state_.show_book(storage_.load_position(book.id).value_or(EreaderLocation{}));
    return true;
}

void EreaderApp::render(Canvas &canvas)
{
    if (state_.view == EreaderView::Reading) {
        if (engine_.render_page(canvas, state_.location)) {
            return;
        }
        engine_.close();
        state_.show_error();
    }
    ereader_render_status(canvas, state_.view);
}

bool EreaderApp::turn_page(Canvas &canvas, int direction)
{
    if (state_.view != EreaderView::Reading) {
        return false;
    }
    const auto result = engine_.turn_page(canvas, direction);
    if (result == EreaderTurn::Error) {
        engine_.close();
        state_.show_error();
        ereader_render_status(canvas, state_.view);
    }
    return result != EreaderTurn::Boundary;
}

void EreaderApp::return_to_library()
{
    if (state_.view == EreaderView::Reading) {
        engine_.close();
    }
    state_.show_library();
}
