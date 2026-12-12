#include "ereader_freeink.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

#include "FreeInkBook.h"
#include "canvas.h"
#include "ereader_pages.h"
#include "layout/ChapterLayout.h"
#include "render/PageRenderer.h"

namespace {
using namespace freeink::book;

constexpr size_t kBookBytes = 256 * 1024;
constexpr size_t kScratchBytes = 384 * 1024;
constexpr size_t kGlyphBytes = 128 * 1024;
constexpr size_t kFrameBytes = 800 * 480 / 8;
constexpr size_t kMaxFileBytes = 16 * 1024 * 1024;
constexpr size_t kMaxSectionBytes = 512 * 1024;

struct FreeMemory {
    void operator()(uint8_t *buffer) const { std::free(buffer); }
};
using Buffer = std::unique_ptr<uint8_t, FreeMemory>;

Buffer allocate(size_t size)
{
#ifdef ESP_PLATFORM
    return Buffer(static_cast<uint8_t *>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
#else
    return Buffer(static_cast<uint8_t *>(std::malloc(size)));
#endif
}

class FileSource : public BookSource {
public:
    explicit FileSource(bool (*can_read)()) : can_read_(can_read) {}

    bool open(const char *path, size_t limit)
    {
        if (!available()) {
            return false;
        }
        file_.reset(std::fopen(path, "rb"));
        struct stat info = {};
        if (!file_ || fstat(fileno(file_.get()), &info) != 0 ||
            !S_ISREG(info.st_mode) || info.st_size <= 0 ||
            static_cast<uint64_t>(info.st_size) > limit) {
            return false;
        }
        size_ = static_cast<uint64_t>(info.st_size);
        return true;
    }

    bool available() const { return !can_read_ || can_read_(); }
    uint64_t size() const override { return size_; }

    int32_t readAt(uint64_t offset, void *dst, uint32_t len) override
    {
        if (!available() || offset > size_ ||
            std::fseek(file_.get(), static_cast<long>(offset), SEEK_SET) != 0) {
            return -1;
        }
        const size_t count = std::fread(dst, 1, std::min<uint64_t>(len, size_ - offset), file_.get());
        return std::ferror(file_.get()) ? -1 : static_cast<int32_t>(count);
    }

private:
    std::unique_ptr<FILE, decltype(&std::fclose)> file_{nullptr, &std::fclose};
    bool (*can_read_)();
    uint64_t size_ = 0;
};

class SelectedPage final : public PageSink {
public:
    SelectedPage(int wanted, TtfFont &font, const FrameTarget &frame, FileSource &source)
        : wanted_(wanted), frame_(frame), source_(source)
    {
        fonts_.add(&font);
    }

    bool onPage(const Page &page) override
    {
        if (!source_.available()) {
            return false;
        }
        if (page.runCount == 0) {
            return true;
        }
        ++last_page;
        if (wanted_ == -1 || wanted_ == last_page) {
            std::memset(frame_.framebuffer, 0xff, frame_.widthBytes * frame_.height);
            PageRenderer::renderText(page, fonts_, frame_);
            found = true;
        }
        return wanted_ != last_page;
    }

    bool found = false;
    int last_page = -1;

private:
    int wanted_;
    FrameTarget frame_;
    FileSource &source_;
    FontChain fonts_;
};
}  // namespace

struct EreaderFreeInk::Session {
    Session(EreaderFormat format, bool (*can_read)()) : source(can_read), format(format) {}

    bool open(const char *path, const uint8_t *font_data, size_t font_size)
    {
        if (!source.open(path, format == EreaderFormat::Text ? kMaxSectionBytes : kMaxFileBytes)) {
            return false;
        }
        book_buffer = allocate(kBookBytes);
        scratch_buffer = allocate(kScratchBytes);
        glyph_buffer = allocate(kGlyphBytes);
        frame_buffer = allocate(kFrameBytes);
        if (!book_buffer || !scratch_buffer || !glyph_buffer || !frame_buffer) {
            return false;
        }
        book_arena.init(book_buffer.get(), kBookBytes);
        scratch.init(scratch_buffer.get(), kScratchBytes);
        glyphs.init(glyph_buffer.get(), kGlyphBytes);
        return font.init(font_data, font_size, glyphs) &&
               (format == EreaderFormat::Text || book.open(source, book_arena, scratch) == BookStatus::Ok);
    }

    EreaderTurn show(Canvas &canvas, int next_section, int next_page, int direction)
    {
        const int sections = format == EreaderFormat::Text ? 1 : static_cast<int>(book.spineCount());
        if (sections == 0 || !source.available()) {
            return EreaderTurn::Error;
        }
        LayoutParams params;
        params.pageWidth = canvas.width();
        params.pageHeight = canvas.height();
        params.marginTop = 60;
        params.marginBottom = 64;
        params.baseSizePx = 23;
        params.font = &font;
        params.embeddedStyles = false;
        const FrameTarget frame{frame_buffer.get(), params.pageWidth, params.pageHeight,
                                static_cast<int16_t>((params.pageWidth + 7) / 8),
                                FrameFormat::Mono1Sharp};
        if (static_cast<size_t>(frame.widthBytes) * frame.height > kFrameBytes) {
            return EreaderTurn::Error;
        }

        for (; next_section >= 0 && next_section < sections; next_section += direction) {
            SelectedPage selected(next_page, font, frame, source);
            BookStatus status;
            if (format == EreaderFormat::Text) {
                status = ChapterLayout::layoutPlainText(source, params, scratch, selected);
            } else {
                const auto *item = book.spineItem(next_section);
                const auto *entry = item && item->href ? book.zip().find(item->href) : nullptr;
                if (!entry || entry->uncompressedSize > kMaxSectionBytes) {
                    return EreaderTurn::Error;
                }
                status = ChapterLayout::layout(source, book.zip(), *entry, item->href,
                                               params, scratch, selected);
            }
            if (status != BookStatus::Ok || !source.available()) {
                return EreaderTurn::Error;
            }
            if (selected.found) {
                section = next_section;
                page = next_page == -1 ? selected.last_page : next_page;
                canvas.clear();
                for (int y = params.marginTop; y < frame.height - params.marginBottom; ++y) {
                    const uint8_t *row = frame.framebuffer + y * frame.widthBytes;
                    for (int x = 0; x < frame.width; ++x) {
                        if ((row[x / 8] & (0x80 >> (x % 8))) == 0) {
                            canvas.draw_pixel(x, y);
                        }
                    }
                }
                ereader_render_controls(canvas, section + 1, page + 1);
                return EreaderTurn::Changed;
            }
            next_page = direction > 0 ? 0 : -1;
        }
        return EreaderTurn::Boundary;
    }

    FileSource source;
    EreaderFormat format;
    Buffer book_buffer;
    Buffer scratch_buffer;
    Buffer glyph_buffer;
    Buffer frame_buffer;
    Arena book_arena;
    Arena scratch;
    Arena glyphs;
    Book book;
    TtfFont font;
    int section = 0;
    int page = 0;
};

EreaderFreeInk::EreaderFreeInk(const uint8_t *font, size_t font_size, bool (*can_read)())
    : font_(font), font_size_(font_size), can_read_(can_read)
{
}
EreaderFreeInk::~EreaderFreeInk() = default;

bool EreaderFreeInk::open(std::string_view path, EreaderFormat format)
{
    close();
    if (format != EreaderFormat::Epub && format != EreaderFormat::Text) {
        return false;
    }
    std::unique_ptr<Session> candidate(new (std::nothrow) Session(format, can_read_));
    if (!candidate || !candidate->open(std::string(path).c_str(), font_, font_size_)) {
        return false;
    }
    session_ = std::move(candidate);
    return true;
}

bool EreaderFreeInk::render_page(Canvas &canvas, EreaderLocation location)
{
    // Persistent content anchors are reserved for a later reader revision.
    return session_ && location.section == 0 && location.offset == 0 &&
           session_->show(canvas, 0, 0, 1) == EreaderTurn::Changed;
}

EreaderTurn EreaderFreeInk::turn_page(Canvas &canvas, int direction)
{
    if (!session_ || (direction != -1 && direction != 1)) {
        return EreaderTurn::Error;
    }
    if (direction == -1 && session_->page == 0) {
        return session_->show(canvas, session_->section - 1, -1, -1);
    }
    return session_->show(canvas, session_->section, session_->page + direction, direction);
}

void EreaderFreeInk::close()
{
    session_.reset();
}
