#pragma once

#include "domain/window.hpp"
#include "result/iat_result.hpp"

#include <type_traits>
#include <cstdint>


struct WindowResult {
    uint64_t id;
    uint64_t ts;
    uint64_t bytes;
    uint64_t packets;
    double   iat_mean;
    double   iat_var;

    static WindowResult from_window(const Window& w, uint8_t wid) {
        auto [iat_mean, iat_var] = finalize(w.iat_stats);

        return {
            wid,
            w.end_ts.value,
            w.byte_count,
            w.packet_count,
            iat_mean,
            iat_var
        };
    }
};

static_assert(std::is_trivially_copyable_v<WindowResult>);
static_assert(sizeof(WindowResult) == 48);
