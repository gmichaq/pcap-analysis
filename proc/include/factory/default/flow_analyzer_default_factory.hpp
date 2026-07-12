#pragma once

#include "config/config.hpp"
#include "domain/packet.hpp"
#include "event/event_sink.hpp"
#include "flow/flow_analyzer.hpp"
#include "output/buffered_binary_file_writer.hpp"
#include "result/flow_result.hpp"

#include <memory>
#include <format>

using DefaultFlowWriter = BufferedBinaryFileWriter<FlowResult>;
using DefaultFlowAnalyzer = FlowAnalyzer<DefaultFlowWriter>;

class FlowAnalyzerDefaultFactory {
public:
    static std::unique_ptr<EventSink<Packet>> create(
        const FlowConfig& flow_cfg,
        DefaultFlowWriter& writer,
        size_t tid
    ) {
        return std::make_unique<DefaultFlowAnalyzer>(
            flow_cfg.timeout_ns,
            FlowKeyBuilder({
                flow_cfg.use_mpls,
                static_cast<uint8_t>(flow_cfg.ipv4_prefix),
                static_cast<uint8_t>(flow_cfg.ipv6_prefix)
            }),
            writer,
            tid                          
        );
    }
};
