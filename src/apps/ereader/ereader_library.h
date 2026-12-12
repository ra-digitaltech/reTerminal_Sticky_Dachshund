#pragma once

#include <string_view>

enum class EreaderFormat { Unsupported, Epub, Text };

struct EreaderBook {
    std::string_view id;
    std::string_view path;
};

// Classifies book filenames before they reach a backend.
EreaderFormat ereader_book_format(std::string_view path);
