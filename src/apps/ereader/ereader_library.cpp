#include "ereader_library.h"

#include <algorithm>
#include <cctype>

EreaderFormat ereader_book_format(std::string_view path)
{
    const auto slash = path.find_last_of('/');
    const auto filename = path.substr(slash == path.npos ? 0 : slash + 1);
    const auto dot = filename.find_last_of('.');
    if (dot == filename.npos || dot == 0) {
        return EreaderFormat::Unsupported;
    }

    const auto extension = filename.substr(dot);
    const auto matches = [extension](std::string_view expected) {
        return std::equal(extension.begin(), extension.end(),
                          expected.begin(), expected.end(),
                          [](unsigned char actual, char lower) {
                              return std::tolower(actual) == lower;
                          });
    };

    if (matches(".epub")) {
        return EreaderFormat::Epub;
    }
    if (matches(".txt")) {
        return EreaderFormat::Text;
    }
    return EreaderFormat::Unsupported;
}
