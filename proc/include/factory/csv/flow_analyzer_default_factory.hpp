#pragma once

#include "config/config.hpp"
#include "domain/packet.hpp"
#include "event/event_sink.hpp"
#include "flow/flow_analyzer.hpp"
#include "output/csv_flow_formatter.hpp"
#include "output/csv_file_writer.hpp"

#include <memory>
#include <format>

using FlowCsvFileWriter = CsvFileWriter<FlowResult, CsvFlowFormatter>;
using DefaultFlowAnalyzer = FlowAnalyzer<FlowCsvFileWriter>;


class FlowAnalyzerDefaultFactory {
public:
    static std::unique_ptr<EventSink<Packet>> create(
        const FlowConfig& flow_cfg,
        const std::filesystem::path& output_dir,
        size_t tid
    ) {
        return std::make_unique<DefaultFlowAnalyzer>(
            flow_cfg.timeout_ns,
            FlowKeyBuilder({
                flow_cfg.use_mpls,
                static_cast<uint8_t>(flow_cfg.ipv4_prefix),
                static_cast<uint8_t>(flow_cfg.ipv6_prefix)
            }),
            FlowCsvFileWriter(output_dir / "flow" / std::format("flow_tid={}.csv", tid)),
            tid                          
        );
    }
};
