#pragma once

#include "pcap/pcap_utils.hpp"

#include <cstdint>


struct DurationNs {
    uint64_t value;

    constexpr explicit DurationNs(uint64_t v = 0) : value(v) {}

    constexpr double to_double() const { return static_cast<double>(value); }
    constexpr double to_seconds() const { return to_double() * 1e-9; }
};


struct TimestampNs {
    uint64_t value;

    constexpr explicit TimestampNs(uint64_t v = 0) : value(v) {}

    static TimestampNs from_pcap(uint32_t sec, uint32_t subsec, PcapTimeUnit unit) {
        uint64_t ns = static_cast<uint64_t>(sec) * 1'000'000'000ULL;

        if (unit == PcapTimeUnit::Nanoseconds) {
            ns += subsec;
        } else {
            ns += static_cast<uint64_t>(subsec) * 1'000ULL;
        }

        return TimestampNs{ns};
    }
};


// Assumes a >= b
constexpr DurationNs operator-(TimestampNs a, TimestampNs b) {
    return DurationNs{a.value - b.value};
}


constexpr TimestampNs operator+(TimestampNs ts, DurationNs d) {
    return TimestampNs{ts.value + d.value};
}

constexpr bool operator<=(DurationNs a, DurationNs b) {
    return a.value <= b.value;
}

constexpr bool operator>=(TimestampNs a, TimestampNs b) {
    return a.value >= b.value;
}
