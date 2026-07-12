#pragma once

#include "event/event_sink.hpp"
#include "event/event_dispatcher.hpp"
#include "domain/window.hpp"
#include "domain/packet.hpp"
#include "result/window_result.hpp"

#include <vector>


template <typename Writer>
class WindowAccumulator : public EventSink<Packet> {
public:
    WindowAccumulator(
        uint64_t duration_ns,
        uint8_t window_id,
        Writer& file_writer,
        size_t thread_id
    ) : window(duration_ns), wid(window_id), writer(file_writer), tid(thread_id)
    {}

    void on_event(const Packet& pkt) override {
        if (window.start_ts.value == 0) {
            window.reset(pkt.timestamp);
        }

        while (pkt.timestamp >= window.end_ts) {
            export_window();
            window.reset(window.end_ts);
        }

        if (window.packet_count > 0) {
            iat::update(window.iat_stats, pkt.timestamp - window.last_packet_ts);
        }

        window.byte_count += pkt.length;
        window.packet_count++;
        window.last_packet_ts = pkt.timestamp;    
    }
    
    void on_error() override {

    }
    
    void on_end_of_stream() override {

    }

private:
    Window window;
    uint8_t wid;
    Writer& writer;
    size_t tid;

    void export_window() {
        writer.write(WindowResult::from_window(window, wid));
    }
};
