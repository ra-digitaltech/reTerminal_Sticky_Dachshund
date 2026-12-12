#pragma once

#include <optional>
#include <string_view>

#include "ereader_state.h"

class EreaderStorage {
public:
    virtual ~EreaderStorage();

    // Returns a validated bookmark for this exact book revision, if any.
    virtual std::optional<EreaderLocation> load_position(
        std::string_view book_id) = 0;
};
