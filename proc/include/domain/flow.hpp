#pragma once

#include "domain/packet_metadata.hpp"
#include "time/iat_stats.hpp"

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <functional>
#include <array>


struct alignas(32) FlowKey {

    /*
     *    IPv4: | 0 (32b) | src ip (32b) |
     *    IPv6: | src ip hi (64b) |
     *    Note: Value is post mask application
     */
    uint64_t a{};

    /*
     *    IPv4: | 0 (64b) |
     *    IPv6: | src ip lo (64b) |
     *    Note: Value is post mask application
     */
    uint64_t b{};

    /*
     *    IPv4: | 0 (32b) | dst ip (32b) |
     *    IPv6: | dst ip hi (64b) |
     *    Note: Value is post mask application
     */
    uint64_t c{};

    /*
     *    | src port (16b) | dst port (16b) |
     *    | protocol (8b) | mpls label (20b) | 0 (4b) |
     */
    uint64_t d{};

    bool operator==(const FlowKey& o) const noexcept {
        return a == o.a && b == o.b && c == o.c && d == o.d;
    }
};


struct FlowKeyHash {

    size_t operator()(const FlowKey& k) const noexcept {
        uint64_t h = k.a ^ k.b ^ k.c ^ k.d;

        h ^= h >> 33;
        h *= 0xff51afd7ed558ccd;
        h ^= h >> 33;

        return h;
    }
};


struct FlowKeyConfig {
    bool use_mpls = false;
    uint8_t ipv4_mask = 32;
    uint8_t ipv6_mask = 128;
};


class FlowKeyBuilder {
public:
    
    FlowKeyBuilder(const FlowKeyConfig& cfg)
    : use_mpls(cfg.use_mpls)
    {
        ipv4_mask = cfg.ipv4_mask == 0
                    ? 0
                    : 0xffffffff << (32 - cfg.ipv4_mask);

        if (cfg.ipv6_mask == 0) {
            ipv6_mask_hi = ipv6_mask_lo = 0;
        } else if (cfg.ipv6_mask <= 64) {
            ipv6_mask_hi = 0xffffffffffffffffULL << (64 - cfg.ipv6_mask);
            ipv6_mask_lo = 0;
        } else {
            ipv6_mask_hi = ~0ULL;
            ipv6_mask_lo = 0xffffffffffffffffULL << (128 - cfg.ipv6_mask);
        }
    }
   
    FlowKey build(const PacketMetadata& m) const noexcept {
        FlowKey k{};

        if ((!use_mpls || !m.has_mpls) && !m.cw_truncated) {
            build_5_tuple_key(k, m);
        } else {
            build_mpls_key(k, m);
        }

        return k;
    }


private:
    bool use_mpls;
    uint32_t ipv4_mask;
    uint64_t ipv6_mask_hi;
    uint64_t ipv6_mask_lo;

    void build_5_tuple_key(FlowKey& k, const PacketMetadata& m) const noexcept {
        if (!m.is_ipv6) {
            std::memcpy(&k.a, m.src_ip.data(), sizeof(uint32_t));
            std::memcpy(&k.c, m.dst_ip.data(), sizeof(uint32_t));

            k.a &= ipv4_mask;
            k.c &= ipv4_mask;
        }

        else {
            std::memcpy(&k.a, m.src_ip.data(), sizeof(uint64_t));
            std::memcpy(&k.b, m.src_ip.data() + 8, sizeof(uint64_t));
            std::memcpy(&k.c, m.dst_ip.data(), sizeof(uint64_t));

            k.a &= ipv6_mask_hi;
            k.b &= ipv6_mask_lo;
            k.c &= ipv6_mask_hi;
        }

        k.d |= uint64_t(m.src_port) << 48;
        k.d |= uint64_t(m.dst_port) << 32;
        k.d |= uint64_t(m.l4_proto) << 24;
    }

    void build_mpls_key(FlowKey& k, const PacketMetadata& m) const noexcept {
        k.d |= uint64_t(m.mpls_label & 0xfffff) << 4;
    }
};


struct FlowStats {
    uint64_t packet_count = 0;
    uint64_t byte_count = 0;

    TimestampNs first_ts;
    TimestampNs last_ts;
    TimestampNs last_packet_ts;

    IATStats iat_stats;

    void merge(const FlowStats& other) {
        if (packet_count == 0) {
            first_ts = other.first_ts;
        } else if (other.packet_count != 0) {
            first_ts = TimestampNs{std::min(first_ts.value, other.first_ts.value)};
        }

        last_ts = TimestampNs{std::max(last_ts.value, other.last_ts.value)};
        last_packet_ts = TimestampNs{std::max(last_packet_ts.value, other.last_packet_ts.value)};

        packet_count += other.packet_count;
        byte_count += other.byte_count;
        iat_stats = iat::merge(iat_stats, other.iat_stats);
    }
};
