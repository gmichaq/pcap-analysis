#pragma once

#include "time/iat_stats.hpp"

#include <cstdint>


struct Window {
    DurationNs duration;
    
    TimestampNs start_ts;
    TimestampNs end_ts;
    TimestampNs last_packet_ts;
    
    uint64_t byte_count;
    uint64_t packet_count;

    IATStats iat_stats;


    explicit Window(uint64_t duration_ns)
    : duration(duration_ns)
    {
        reset(TimestampNs{0});
    }

    void reset(TimestampNs window_start_ts) {
        start_ts = window_start_ts;
        end_ts = window_start_ts + duration;
    
        byte_count = 0;
        packet_count = 0;

        iat_stats.reset();
    }
};
