#pragma once

#include "config/config.hpp"
#include "domain/packet.hpp"
#include "event/event_dispatcher.hpp"
#include "event/event_sink.hpp"
#include "factory/default/flow_analyzer_default_factory.hpp"
#include "factory/default/window_accumulator_default_factory.hpp"
#include "pcap/pcap_reader.hpp"
#include "pcap/pcap_utils.hpp"

#include <memory>
#include <vector>
#include <unordered_set>


class AnalysisPipeline {
public:
    AnalysisPipeline(
        const Config& cfg,
        const PcapReaderParams& reader_params,
        const std::filesystem::path& output_dir,
        size_t tid
    ) : reader(packet_dispatcher, reader_params), flow_analyzer(nullptr),
        flow_writer(nullptr), window_writer(nullptr)
    {
        // Flow analyzer
        if (cfg.flow.enabled) {
            flow_writer = std::make_unique<DefaultFlowWriter>(
                 output_dir / "flow" / std::format("tid={}.bin", tid)
            );
            auto flow = FlowAnalyzerDefaultFactory::create(
                cfg.flow, *flow_writer, tid
            );
            auto* flow_ptr = flow.get();
            packet_dispatcher.add_sink(flow_ptr);
            packet_sinks.push_back(std::move(flow));
            flow_analyzer = static_cast<DefaultFlowAnalyzer*>(flow_ptr);
        }

        // Base window accumulators
        if (cfg.windows.enabled) {
            window_writer = std::make_unique<DefaultWindowWriter>(
                output_dir / "window" / std::format("tid={}.bin", tid)
            );
        
            for (const auto& [wid, duration_ns, _] : cfg.windows.window_metadata) {
                auto [it, inserted] = windows.emplace(duration_ns);

                if (!inserted)
                    continue;

                auto acc = WindowAccumulatorDefaultFactory::create(
                    duration_ns, wid, *window_writer, tid
                );

                packet_dispatcher.add_sink(acc.get());
                packet_sinks.push_back(std::move(acc));
            }
        }
    }

    // Disable copying
    AnalysisPipeline(const AnalysisPipeline&) = delete;
    AnalysisPipeline& operator=(const AnalysisPipeline&) = delete;

    // Allow moving
    AnalysisPipeline(AnalysisPipeline&&) = default;
    AnalysisPipeline& operator=(AnalysisPipeline&&) = default;
    
    void run() {
        reader.run();
    }
    
    void merge_flows(const AnalysisPipeline& other) {
        if (flow_analyzer)
            flow_analyzer->merge_flows(*other.flow_analyzer);
    }

    
    void export_flows() const {
        if (flow_analyzer)
            flow_analyzer->export_flows();
    }
    
private:
    // Event dispatchers
    EventDispatcher<Packet> packet_dispatcher;
    std::unordered_set<uint64_t> windows;

    // Ownership containers
    std::vector<std::unique_ptr<EventSink<Packet>>> packet_sinks;

    PcapReader reader;
    DefaultFlowAnalyzer* flow_analyzer;

    // File writers
    std::unique_ptr<DefaultFlowWriter> flow_writer;
    std::unique_ptr<DefaultWindowWriter> window_writer;
};
