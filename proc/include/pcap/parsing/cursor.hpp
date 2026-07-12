#pragma once

#include <cstddef>
#include <cstdint>


struct Cursor {
    const uint8_t* ptr;
    size_t len;

    bool advance(size_t n) {
        if (len < n) return false;
        ptr += n;
        len -= n;
        return true;
    }
};
