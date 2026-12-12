# FreeInkBook

This component includes FreeInkBook and the TTF portions of FreeInkFont from
[FreeInk SDK revision 86852d5](https://github.com/Free-Ink/freeink-sdk/tree/86852d5077c40069722cbb5f4e11835a3c23a988).
See [LICENSE](LICENSE), [NOTICE](NOTICE), and the license files and source
headers under `book/third_party` and `font/third_party`.
The bundled [DejaVu Sans license](fonts/DEJAVU-LICENSE) accompanies the
font from the SDK's test fixtures.

The ESP-IDF component builds the EPUB/TXT layout, rendering and font code.
The three book headers that re-export FreeInkFont use a qualified include
path to avoid a collision with Sticky's `font.h` on case-insensitive
filesystems. The assembly source embeds the pinned TTF in flash.
