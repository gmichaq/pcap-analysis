#pragma once

#include "domain/flow.hpp"
#include "result/iat_result.hpp"

#include <type_traits>
#include <cstdint>


struct FlowResult {
    uint64_t bytes;
    uint64_t packets;
    double duration;
    double iat_mean;
    double iat_var;
    
    static FlowResult from_flow_stats(const FlowStats& stats) {
        double duration = (stats.last_ts - stats.first_ts).to_seconds();
        auto [iat_mean, iat_var] = finalize(stats.iat_stats);
    
        return {
            stats.byte_count,
            stats.packet_count,
            duration,
            iat_mean,
            iat_var
        };
    }
};

static_assert(std::is_trivially_copyable_v<FlowResult>);
static_assert(sizeof(FlowResult) == 40);
