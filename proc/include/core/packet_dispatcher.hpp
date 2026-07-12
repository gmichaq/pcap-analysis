#pragma once

#include "core/ipacket_sink.hpp"

#include <vector>


class PacketDispatcher {
public:
    PacketDispatcher() = default;
    
    void add_sink(IPacketSink* sink) {
        sinks.push_back(sink);
    }

    void dispatch(const Packet& pkt) {
        for (auto* s : sinks)
            s->on_packet(pkt);
    }

    void error() {
        for (auto* s : sinks)
            s->on_error();
    }

    void end() {
        for (auto* s : sinks)
            s->on_end_of_stream();
    }

private:
    std::vector<IPacketSink*> sinks;
};
