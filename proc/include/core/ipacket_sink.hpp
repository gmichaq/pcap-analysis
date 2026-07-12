#pragma once

#include "domain/packet.hpp"


struct IPacketSink {
    virtual void on_packet(const Packet&) = 0;
    virtual void on_error() = 0;
    virtual void on_end_of_stream() = 0;
    virtual ~IPacketSink() = default;
};
