#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")/.."
build_dir="${1:-${TMPDIR:-/tmp}/sticky_ereader_tests}"
mkdir -p "$build_dir"
build_dir="$(cd "$build_dir" && pwd)"
vendor=components/freeink_book
app=src/apps/ereader
includes=(-I"$vendor/book/include" -I"$vendor/font/include" -Isrc/ui -I"$app")
private_includes=(-I"$vendor/font/include/freeink_font" -I"$vendor/font/third_party/stb"
                  -I"$vendor/book/third_party/expat" -I"$vendor/book/third_party/libunibreak"
                  -I"$vendor/book/third_party/pngle" -I"$vendor/book/third_party/tjpgd")
objects=()

python3 test/make_ereader_fixture.py "$build_dir"
for source in "$vendor"/book/src/vendor/*.c "$vendor"/font/src/*.c; do
    object="$build_dir/$(basename "$source").o"
    "${CC:-cc}" -std=c99 -O2 "${includes[@]}" "${private_includes[@]}" -c "$source" -o "$object"
    objects+=("$object")
done
for source in "$vendor"/book/src/*.cpp "$vendor"/book/src/*/*.cpp "$vendor"/font/src/*.cpp; do
    case "$source" in
        */BookCatalog.cpp|*/PageCache.cpp) continue ;;
    esac
    object="$build_dir/$(basename "$source").o"
    "${CXX:-c++}" -std=c++17 -O2 "${includes[@]}" "${private_includes[@]}" -c "$source" -o "$object"
    objects+=("$object")
done

"${CXX:-c++}" -std=c++17 -O2 -Wall -Wextra -Werror "${includes[@]}" \
    test/ereader_render_test.cpp "$app/ereader_engine.cpp" "$app/ereader_freeink.cpp" \
    "$app/ereader_pages.cpp" src/ui/canvas.cpp src/ui/font.cpp "${objects[@]}" \
    -o "$build_dir/ereader_render_test"
"$build_dir/ereader_render_test" "$vendor/fonts/DejaVuSans.ttf" "$build_dir"
echo "[host-test] PASS e-reader EPUB and TXT rendering and page turns"
