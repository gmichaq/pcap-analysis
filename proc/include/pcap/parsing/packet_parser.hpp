#pragma once

#include "pcap/parsing/cursor.hpp"
#include "domain/packet_metadata.hpp"

#include <array>
#include <cstdint>
#include <unordered_map>
#include <iostream>


class PacketParser {
public:
    struct Config {
        uint8_t ipv4_prefix = 32;
        uint8_t ipv6_prefix = 128;
        bool bundle_by_mpls = false;
    };

    explicit PacketParser(Config cfg);

    ~PacketParser() = default;

    bool parse(const uint8_t* data, size_t len, PacketMetadata& meta);

private:
    Config config_;

    // Fragment support (IPv4 only here for clarity)
    struct FragmentKey {
        uint32_t src;
        uint32_t dst;
        uint16_t id;
        uint8_t proto;

        bool operator==(const FragmentKey& o) const {
            return src==o.src && dst==o.dst &&
                   id==o.id && proto==o.proto;
        }
    };

    struct FragmentKeyHash {
        size_t operator()(const FragmentKey& k) const {
            return std::hash<uint64_t>()(
                (uint64_t) k.src << 32 | k.dst
            ) ^ k.id ^ k.proto;
        }
    };

    struct L4Info {
        uint16_t src_port;
        uint16_t dst_port;
    };

    std::unordered_map<FragmentKey, L4Info, FragmentKeyHash> frag_cache_;

    // ---- Layer parsers ----
    bool parse_ethernet(Cursor& c, uint16_t& ethertype);
    bool parse_vlan(Cursor& c, uint16_t& ethertype);
    bool parse_mpls(Cursor& c, PacketMetadata& meta, uint16_t& ethertype);
    bool parse_ipv4(Cursor& c, PacketMetadata& meta);
    bool parse_ipv6(Cursor& c, PacketMetadata& meta);
    void parse_l4(Cursor& c, PacketMetadata& meta);
};
