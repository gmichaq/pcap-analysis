#pragma once

#include "domain/packet.hpp"
#include "event/event_dispatcher.hpp"
#include "pcap/pcap_utils.hpp"
#include "pcap/parsing/packet_parser.hpp"

#include <string>
#include <unordered_map>


// Constants
#define IP_HEADER_OFFSET 14
#define IPv4 4

// Error codes
#define E_NOT_IMPLEMENTED 1
#define E_TRUNCATED 2


class PcapReader {
public:
    explicit PcapReader(EventDispatcher<Packet>& dispatcher,
                        const PcapReaderParams& params);

    ~PcapReader() = default;

    void run();

private:
    EventDispatcher<Packet>& dispatcher;
    PacketParser parser;
    uint8_t* begin;
    uint8_t* end;
    PcapTimeUnit time_unit;
};

