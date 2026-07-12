#include "pcap/parsing/packet_parser.hpp"

#include <cstring>
#include <arpa/inet.h>


PacketParser::PacketParser(Config cfg)
: config_(cfg)
{}


bool PacketParser::parse(const uint8_t* data, size_t len, PacketMetadata& meta)
{
    Cursor c{data, len};
    uint16_t ethertype;

    if (!parse_ethernet(c, ethertype))
        return false;

    // VLAN stacking
    while (ethertype == 0x8100 || ethertype == 0x88A8) {
        if (!parse_vlan(c, ethertype))
            return false;
    }

    // MPLS stacking
    if (ethertype == 0x8847 || ethertype == 0x8848) {
        if (!parse_mpls(c, meta, ethertype))
            return false;
    }

    if (ethertype == 0x800) {
        if (!parse_ipv4(c, meta))
            return false;
    }
    else if (ethertype == 0x86DD) {
        if (!parse_ipv6(c, meta))
            return false;
    }

    return true;
}


bool PacketParser::parse_ethernet(Cursor& c,
                                  uint16_t& ethertype)
{
    if (c.len < 14)
        return false;

    ethertype = ntohs(
                      *reinterpret_cast<const uint16_t*>(c.ptr + 12));

    return c.advance(14);
}


bool PacketParser::parse_vlan(Cursor& c, uint16_t& ethertype)
{
    if (c.len < 4) return false;

    ethertype = ntohs(
                      *reinterpret_cast<const uint16_t*>(c.ptr + 2));

    return c.advance(4);
}


bool PacketParser::parse_mpls(Cursor& c,
                              PacketMetadata& meta,
                              uint16_t& ethertype)
{
    bool top_label = true;
    meta.has_mpls = true;
    

    while (true) {
        if (c.len < 4)
            return false;

        uint32_t entry =
            ntohl(*reinterpret_cast<const uint32_t*>(c.ptr));

        if (top_label) {
            meta.mpls_label = (entry >> 12) & 0xFFFFF;
            top_label = false;
        }

        bool bottom = entry & 0x100;

        if (!c.advance(4))
            return false;

        if (bottom)
            break;
    }

    // Infer next protocol from IP version
    if (c.len < 1)
        return false;

    uint8_t version = c.ptr[0] >> 4;

    if (version == 4) {
        ethertype = 0x0800;
    } else if (version == 6) {
        ethertype = 0x86DD;
    } else if (version == 0) {
        meta.cw_truncated = true;
    } else {
        std::cout << "Unknown IP version: " << version << std::endl;
        return false;
    }
    
    return true;
}


bool PacketParser::parse_ipv4(Cursor& c,
                              PacketMetadata& meta)
{
    if (c.len < 20)
        return false;

    uint8_t ihl = (c.ptr[0] & 0x0F) * 4;
    if (c.len < ihl)
        return false;

    meta.is_ipv6 = false;
    
    uint32_t src = *reinterpret_cast<const uint32_t*>(c.ptr + 12);
    uint32_t dst = *reinterpret_cast<const uint32_t*>(c.ptr + 16);

    std::memcpy(meta.src_ip.data(), &src, 4);
    std::memcpy(meta.dst_ip.data(), &dst, 4);

    uint16_t frag = ntohs(
                          *reinterpret_cast<const uint16_t*>(c.ptr + 6));

    uint16_t offset = frag & 0x1FFF;
    bool more = frag & 0x2000;

    uint16_t id = ntohs(
                        *reinterpret_cast<const uint16_t*>(c.ptr + 4));

    meta.l4_proto = c.ptr[9];

    if (!c.advance(ihl))
        return false;

    bool is_fragment = offset || more;

    if (!is_fragment) {
        parse_l4(c, meta);
    } else {
        FragmentKey key{src, dst, id, meta.l4_proto};

        if (offset == 0) { // this is the first fragment
            parse_l4(c, meta);
            frag_cache_[key] = {meta.src_port, meta.dst_port};
        } else { // NOT the first fragment
            auto it = frag_cache_.find(key);
            if (it != frag_cache_.end()) { // first fragment received
                meta.src_port = it->second.src_port;
                meta.dst_port = it->second.dst_port;
            } else { // can't assign ports -> ignore fragment
                return false;
            }
        }
    }

    return true;
}


bool PacketParser::parse_ipv6(Cursor& c,
                              PacketMetadata& meta)
{
    if (c.len < 40)
        return false;

    meta.is_ipv6 = true;

    // Copy addresses
    std::memcpy(meta.src_ip.data(), c.ptr + 8, 16);
    std::memcpy(meta.dst_ip.data(), c.ptr + 24, 16);

    uint8_t next = c.ptr[6];

    if (!c.advance(40))
        return false;

    bool first_fragment = true;

    // Walk extension header chain
    while (true) {

        switch (next) {

            // Hop-by-Hop, Routing, Dest-Opts
        case 0:   // Hop-by-Hop
        case 43:  // Routing
        case 60:  // Destination Options
            {
                if (c.len < 8)
                    return false;

                uint8_t new_next = c.ptr[0];
                uint8_t hdr_len  = c.ptr[1];

                size_t size = (hdr_len + 1) * 8;

                if (!c.advance(size))
                    return false;

                next = new_next;
                break;
            }

        // Fragment header
        case 44:
            {
                if (c.len < 8)
                    return false;

                uint16_t off_flags =
                    ntohs(*reinterpret_cast<const uint16_t*>(c.ptr + 2));

                uint16_t offset = off_flags >> 3;

                next = c.ptr[0];

                if (!c.advance(8))
                    return false;

                if (offset != 0)
                    first_fragment = false;

                break;
            }

        // AH (Authentication Header)
        case 51:
            {
                if (c.len < 8)
                    return false;

                uint8_t new_next = c.ptr[0];
                uint8_t payload_len = c.ptr[1];

                size_t size = (payload_len + 2) * 4;

                if (!c.advance(size))
                    return false;

                next = new_next;
                break;
            }

        // ESP — cannot parse beyond this
        case 50:
            meta.l4_proto = next;
            return true;

        default:
            meta.l4_proto = next;

            if (first_fragment)
                parse_l4(c, meta);

            return true;
        }
    }
}


static inline void extract_ports(Cursor& c, PacketMetadata& meta)
{
    if (c.len >= 4)
        return;
    
    meta.src_port = ntohs(*reinterpret_cast<const uint16_t*>(c.ptr));
    meta.dst_port = ntohs(*reinterpret_cast<const uint16_t*>(c.ptr + 2));
}

void PacketParser::parse_l4(Cursor& c,
                            PacketMetadata& meta)
{
    switch (meta.l4_proto) {
    case 6: // TCP
        extract_ports(c, meta);
        break;

    case 17: // UDP
        extract_ports(c, meta);
        break;

    default:
        break;
    }
}
