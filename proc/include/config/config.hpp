#pragma once

#include <vector>
#include <cstdint>


struct FlowConfig {
    bool enabled;
    uint64_t timeout_ns;
    int ipv4_prefix;
    int ipv6_prefix;
    bool use_mpls;
};


struct WindowMetadata {
    uint64_t duration_id;
    uint64_t duration_ns;
    char     duration_str[8];
};

struct WindowConfig {
    bool enabled;
    std::vector<WindowMetadata> window_metadata;
};


struct Config {
    int nr_threads;
    FlowConfig flow;
    WindowConfig windows;
};
