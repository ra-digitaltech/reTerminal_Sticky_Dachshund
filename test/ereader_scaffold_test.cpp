#include <cassert>

#include "canvas.h"
#include "ereader_app.h"

namespace {

class FakeEngine final : public EreaderEngine {
public:
    bool open(std::string_view path, EreaderFormat format) override
    {
        ++opens;
        assert(path == "/Books/Sample.EPUB");
        assert(format == EreaderFormat::Epub);
        return allow_open;
    }

    bool render_page(Canvas &canvas, EreaderLocation location) override
    {
        assert(location.section == 2 && location.offset == 17);
        canvas.draw_pixel(5, 5);
        return allow_render;
    }

    void close() override { ++closes; }

    int opens = 0;
    int closes = 0;
    bool allow_open = true;
    bool allow_render = true;
};

class FakeStorage final : public EreaderStorage {
public:
    std::optional<EreaderLocation> load_position(std::string_view book_id) override
    {
        assert(book_id == "sample-rev-1");
        return EreaderLocation{2, 17};
    }
};

}  // namespace

int main()
{
    assert(ereader_book_format("/Books/notes.Txt") == EreaderFormat::Text);
    assert(ereader_book_format("/Books/.epub") == EreaderFormat::Unsupported);
    assert(ereader_book_format("/Books/tmp.epub/") == EreaderFormat::Unsupported);
    assert(ereader_book_format("/Books/sample.epub.pdf") == EreaderFormat::Unsupported);

    uint8_t framebuffer[480 / 4 * 800] = {};
    Canvas canvas(480, 800, framebuffer, sizeof(framebuffer));
    canvas.clear();

    FakeEngine engine;
    FakeStorage storage;
    const EreaderBook book{"sample-rev-1", "/Books/Sample.EPUB"};
    {
        EreaderApp app(engine, storage);
        assert(app.state().view == EreaderView::Library);
        assert(!app.open_book({"sample-rev-1", "/Books/sample.pdf"}));
        assert(engine.opens == 0);

        engine.allow_open = false;
        assert(!app.open_book(book));
        assert(app.state().view == EreaderView::Error);
        assert(engine.closes == 0);

        engine.allow_open = true;
        assert(app.open_book(book));
        assert(app.state().view == EreaderView::Reading);
        app.render(canvas);
        assert(canvas.pixel_at(5, 5) == GrayLevel::Black);

        engine.allow_render = false;
        app.render(canvas);
        assert(app.state().view == EreaderView::Error);
        assert(canvas.pixel_at(5, 5) == GrayLevel::White);
        assert(engine.closes == 1);

        app.return_to_library();
        assert(app.state().view == EreaderView::Library);
        assert(engine.closes == 1);
        assert(app.open_book(book));
    }
    assert(engine.closes == 2);
}
