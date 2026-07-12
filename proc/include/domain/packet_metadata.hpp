#pragma once

#include <cstdint>
#include <array>


struct PacketMetadata {
    // MPLS
    bool has_mpls = false;
    uint32_t mpls_label = 0;

    // L3, network order
    bool is_ipv6 = false;
    std::array<uint8_t, 16> src_ip{};
    std::array<uint8_t, 16> dst_ip{};

    // L4
    uint8_t l4_proto = 0;
    uint16_t src_port = 0;
    uint16_t dst_port = 0;

    // Header truncation flag
    bool cw_truncated = false;
};
