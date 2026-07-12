#pragma once

#include "domain/packet.hpp"
#include "domain/flow.hpp"
#include "event/event_sink.hpp"
#include "result/flow_result.hpp"

#include <vector>
#include <unordered_map>
#include <cmath>

#include <syncstream>


template <typename Writer>
class FlowAnalyzer : public EventSink<Packet> {
public:
    explicit FlowAnalyzer(uint64_t, FlowKeyBuilder, Writer&, size_t);
    
    ~FlowAnalyzer() = default;
    
    void on_event(const Packet&) override;
    void on_error() override;
    void on_end_of_stream() override;

    void merge_flows(const FlowAnalyzer&);
    void export_flows();

private:
    DurationNs timeout;
    FlowKeyBuilder key_builder;
    Writer& writer;
    size_t tid;
    uint64_t rcv_pkts;
    std::unordered_map<FlowKey, FlowStats, FlowKeyHash> flows{};

    void expire_flows(TimestampNs current_ts);
    void export_flow(const FlowStats& stats);
};


template <typename Writer>
FlowAnalyzer<Writer>::FlowAnalyzer(
    uint64_t timeout_ns,
    FlowKeyBuilder builder,
    Writer& file_writer,
    size_t thread_id
) : timeout(timeout_ns), key_builder(std::move(builder)),
    writer(file_writer), tid(thread_id), rcv_pkts(0)
{}


// static std::string ipstr(uint64_t bytes) {
//     std::string s;
//     for (size_t i = 0; i < 4; ++i) {
// 	s += std::to_string((bytes >> (8 * i)) & 0xff);
// 	if (i < 3) s += ".";
//     }
//     return s;
// }

template <typename Writer>
void FlowAnalyzer<Writer>::on_event(const Packet& pkt)
{
    rcv_pkts++;
    if (rcv_pkts % 1'000'000ULL == 0) {
	// std::osyncstream(std::cout)
	// << "Thread: " << tid << ", packet no. " << rcv_pkts << "\n"
	// << "\t#flows: " << flows.size() << "\n"
	// << "\t#expired: " << expire_flows(pkt.timestamp) << std::endl;
	expire_flows(pkt.timestamp);
    }

    

    FlowKey k = key_builder.build(pkt.metadata);
    // if (flows.find(k) == flows.end()) {
    // 	std::cout << "New flow: ";
    // } else {
    // 	std::cout << "Existing flow: ";
    // }
    // std::cout << "src ip " << ipstr(k.a) << ", dst ip: " << ipstr(k.c) << std::endl;
    // std::cout << "Timestamp: " << pkt.timestamp << '\n' << std::endl;


    auto& stats = flows[k];

    if (stats.packet_count > 0) {
	iat::update(stats.iat_stats, pkt.timestamp - stats.last_packet_ts);
    } else {
	stats.first_ts = pkt.timestamp;
    }
    
    stats.packet_count++;
    stats.byte_count += pkt.length;
    stats.last_packet_ts = pkt.timestamp;
    stats.last_ts = pkt.timestamp;
}


template <typename Writer>
void FlowAnalyzer<Writer>::on_error()
{

}


template <typename Writer>
void FlowAnalyzer<Writer>::on_end_of_stream()
{

}


template <typename Writer>
void FlowAnalyzer<Writer>::merge_flows(const FlowAnalyzer<Writer>& next)
{
    for (const auto& [key, next_stats] : next.flows) {
	auto it = flows.find(key);

	if (it == flows.end()) {
	    flows[key] = next_stats;
	} else if (next_stats.first_ts - it->second.last_packet_ts <= timeout) {
	    it->second.merge(next_stats);
	} else {
	    export_flow(it->second);
	    flows[key] = next_stats;
	}
    }
}


template <typename Writer>
void FlowAnalyzer<Writer>::export_flows()
{
    for (const auto& [key, stats] : flows)
	export_flow(stats);
}


template <typename Writer>
void FlowAnalyzer<Writer>::expire_flows(TimestampNs cur_ts)
{
    for (auto it = flows.begin(); it != flows.end();) {
	if (cur_ts - it->second.last_packet_ts <= timeout) {
	    ++it;
	} else {
	    export_flow(it->second);
	    it = flows.erase(it);
	}
    }
}


template <typename Writer>
void FlowAnalyzer<Writer>::export_flow(const FlowStats& stats)
{
    writer.write(FlowResult::from_flow_stats(stats));
}

