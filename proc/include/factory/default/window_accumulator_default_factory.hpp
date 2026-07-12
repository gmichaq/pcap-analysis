#pragma once

#include "domain/packet.hpp"
#include "event/event_sink.hpp"
#include "output/buffered_binary_file_writer.hpp"
#include "result/window_result.hpp"
#include "window/window_accumulator.hpp"

#include <memory>
#include <format>

using DefaultWindowWriter = BufferedBinaryFileWriter<WindowResult>;
using DefaultWindowAccumulator = WindowAccumulator<DefaultWindowWriter>;


class WindowAccumulatorDefaultFactory {
public:
    static std::unique_ptr<EventSink<Packet>> create(
        uint64_t duration_ns,
        uint8_t wid,
        DefaultWindowWriter& writer,
        size_t tid
    ) {
        return std::make_unique<DefaultWindowAccumulator>(
            duration_ns,
            wid,
            writer,
            tid
        );
    }
};


