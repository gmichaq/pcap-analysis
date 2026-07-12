#include "pcap/pcap_reader.hpp"

#include <stdexcept>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>

#include <iostream>


PcapReader::PcapReader(EventDispatcher<Packet>& d, const PcapReaderParams& params)
: dispatcher(d),
parser({params.ipv4_bits, params.ipv6_bits, params.mpls}),
begin(params.begin), end(params.end), time_unit(params.time_unit)
{}


void PcapReader::run()
{
    uint8_t* ptr = begin;

    madvise(begin, end - begin, MADV_SEQUENTIAL);

    while (ptr + sizeof(PcapRecordHeader) < end) {
        auto hdr = reinterpret_cast<const PcapRecordHeader*>(ptr);
        ptr += sizeof(PcapRecordHeader);

        if (ptr + hdr->cap_len > end)
            break;
    
        Packet pkt;
        pkt.timestamp = TimestampNs::from_pcap(
                                               hdr->ts_sec, hdr->ts_subsec, time_unit
                                               );

        pkt.length = hdr->orig_len;

        if (parser.parse(ptr, hdr->cap_len, pkt.metadata))
            dispatcher.dispatch(pkt);
    
        ptr += hdr->cap_len;
    }

    madvise(begin, end - begin, MADV_DONTNEED);    

    dispatcher.end();
}
