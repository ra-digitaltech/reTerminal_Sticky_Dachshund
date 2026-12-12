#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "canvas.h"
#include "ereader_freeink.h"

namespace {
bool available = true;
bool can_read() { return available; }

void preview(const Canvas &canvas, const std::string &filename)
{
    std::ofstream output(filename, std::ios::binary);
    output << "P5\n" << canvas.width() << ' ' << canvas.height() << "\n255\n";
    for (int y = 0; y < canvas.height(); ++y) {
        for (int x = 0; x < canvas.width(); ++x) {
            output.put(static_cast<char>(static_cast<unsigned>(canvas.pixel_at(x, y)) * 85U));
        }
    }
    assert(output.good());
}
}  // namespace

int main(int argc, char **argv)
{
    assert(argc == 3);
    std::ifstream font_file(argv[1], std::ios::binary);
    const std::vector<uint8_t> font((std::istreambuf_iterator<char>(font_file)), {});
    assert(!font.empty());
    const std::string folder = argv[2];
    EreaderFreeInk reader(font.data(), font.size(), can_read);
    std::vector<uint8_t> pixels(800 * 480 / 4);
    Canvas canvas(800, 480, pixels.data(), pixels.size());
    assert(!reader.open(folder + "/missing.epub", EreaderFormat::Epub));
    assert(!reader.open(folder + "/Sticky Library Test.txt", EreaderFormat::Epub));

    for (const auto rotation : {CanvasRotation::Deg0, CanvasRotation::Deg90Clockwise}) {
        canvas.set_rotation(rotation);
        assert(reader.open(folder + "/Sticky Library Test.epub", EreaderFormat::Epub));
        assert(reader.render_page(canvas, {}));
        unsigned ink = 0;
        for (int y = 60; y < canvas.height() - 64; ++y) {
            for (int x = 0; x < canvas.width(); ++x) {
                ink += canvas.pixel_at(x, y) == GrayLevel::Black;
            }
        }
        assert(ink > 1000U);
        const auto first_page = pixels;
        preview(canvas, folder + (canvas.width() > canvas.height()
                                      ? "/ereader-landscape.pgm" : "/ereader-portrait.pgm"));
        assert(reader.turn_page(canvas, -1) == EreaderTurn::Boundary);
        assert(pixels == first_page);
        assert(reader.turn_page(canvas, 1) == EreaderTurn::Changed);
        assert(pixels != first_page);
        assert(reader.turn_page(canvas, -1) == EreaderTurn::Changed);
        assert(pixels == first_page);
        unsigned turns = 0;
        EreaderTurn turn;
        do {
            turn = reader.turn_page(canvas, 1);
            ++turns;
        } while (turn == EreaderTurn::Changed && turns < 30U);
        assert(turn == EreaderTurn::Boundary && turns > 2U);
        assert(reader.turn_page(canvas, -1) == EreaderTurn::Changed);
        available = false;
        assert(reader.turn_page(canvas, 1) == EreaderTurn::Error);
        available = true;
        reader.close();
    }

    assert(reader.open(folder + "/Sticky Library Test.txt", EreaderFormat::Text));
    assert(reader.render_page(canvas, {}));
    assert(reader.turn_page(canvas, 1) == EreaderTurn::Changed);
}
