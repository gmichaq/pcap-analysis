#pragma once

#include "domain/packet_metadata.hpp"
#include "time/time.hpp"

#include <cstdint>
#include <array>


struct Packet {
    // From PCAP record header
    TimestampNs timestamp;
    uint32_t length;

    // From packet headers
    PacketMetadata metadata;
};
