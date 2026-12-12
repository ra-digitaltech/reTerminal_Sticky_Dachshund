#include "ereader_state.h"

void EreaderState::show_library()
{
    *this = {};
}

void EreaderState::show_book(EreaderLocation start)
{
    view = EreaderView::Reading;
    location = start;
}

void EreaderState::show_error()
{
    view = EreaderView::Error;
    location = {};
}
