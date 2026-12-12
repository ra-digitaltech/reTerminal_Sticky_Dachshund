# My Little Library

My Little Library is an offline reader on page two of the Sticky Dachshund
launcher, beside Mood Tracker. It reads DRM-free, text-based EPUB and UTF-8
TXT from microSD and supports **Previous** and **Next** across pages and EPUB
sections.

## First device test

1. On a FAT32 microSD card, create a folder named `books` at the root. Copy
   a small DRM-free EPUB or UTF-8 TXT into that folder. To generate a sample of
   each, run `python3 test/make_ereader_fixture.py /tmp/sticky-reader-samples`
   from the repository root.
2. Build the `sticky-release` environment from a fresh checkout of this
   branch. Upload only when ready to test on your own Sticky.

   ```bash
   pio run -e sticky-release
   pio run -e sticky-release -t upload
   ```

3. Open the launcher, advance to page two, and tap **My Little Library**.
   Select the test EPUB. Check that the first page is readable, turn forward
   into the second section, then turn back. Repeat with the TXT.
4. Return to the library, then switch to an original app and confirm that
   the display still refreshes and your saved data is present. Try the reader
   with the card removed, then reinsert it and use **Rescan microSD** if
   needed. Verify sleep and wake on battery power.

The upload uses the existing flash partition layout and requires no erase.
The reader opens books read-only, leaves the card unchanged, and returns to
the library when it loses the foreground or wakes from deep sleep.

## Current scope

- Up to seven books from the first 128 directory entries in `/books`. EPUB files are limited
  to 16 MiB, and individual chapters and TXT files to 512 KiB.
- Text-first EPUB layout with DejaVu Sans. EPUB images and publisher
  stylesheets are outside this first version. Font coverage depends on
  DejaVu Sans. Books with DRM or unsupported EPUB containers can fail to open.
- Pages are laid out on demand. Late pages in long chapters can take longer
  to open. Reading position, bookmarks and typography settings are future
  work.

## Implementation and extension points

- [Device integration](../src/apps/ereader/ereader_device.cpp) mounts the card
  on the existing SPI2 bus, synchronizes with the app lifecycle, reads the
  catalog and handles touch. It closes the book and unmounts before passing
  display ownership or allowing sleep. The panel and card use separate
  chip selects. [Seeed's microSD wiring reference](https://www.seeedstudio.com/sticky/docs/en/device-guide/arduino-peripherals/#using-a-microsd-card)
- [FreeInkBook adapter](../src/apps/ereader/ereader_freeink.cpp) reads the book
  file, paginates it with bounded PSRAM arenas, renders monochrome text and
  copies it into the rotated firmware Canvas. The pinned engine, font and
  licenses are in the [FreeInkBook component](../components/freeink_book/README.md).
- [State](../src/apps/ereader/ereader_state.h) and
  [storage interface](../src/apps/ereader/ereader_storage.h) define the seam
  for book-relative anchors. To add resume and bookmarks, use a section and
  character offset keyed to the book revision. A bounded layout cache can
  keep page turns fast and allow reflow when typography or viewport changes.
- Personal newspaper editions can use the same DRM-free EPUB path. Covers,
  a table of contents, reading statistics, and optional pet milestones can
  build on the reader once card handling and sleep are verified on hardware.

## Host verification

Run `./tools/run_host_tests.sh` for the whole suite, or
`./tools/run_ereader_tests.sh /tmp/sticky-ereader` to test the real EPUB/TXT
engine and produce portrait and landscape Canvas previews. These are host
renders. The microSD bus, display refresh behavior and wake behavior need
physical acceptance.
