#pragma once

#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>


struct PcapGlobalHeader {
    uint32_t magic;
    uint16_t version_major;
    uint16_t version_minor;
    uint32_t reserved1;
    uint32_t reserved2;
    uint32_t snaplen;
    uint32_t network;
};


struct PcapRecordHeader {
    uint32_t ts_sec;
    uint32_t ts_subsec;
    uint32_t cap_len;
    uint32_t orig_len;
};


enum class PcapTimeUnit {
    Microseconds,
    Nanoseconds
};


struct PcapReaderParams {
    uint8_t* begin;
    uint8_t* end;
    PcapTimeUnit time_unit;
    uint8_t ipv4_bits;
    uint8_t ipv6_bits;
    bool mpls;
};


class PcapUtils {
public: 
    explicit PcapUtils(const char* path) {
        fd = open(path, O_RDONLY);
        if (fd == -1)
            throw std::runtime_error("open failed");

        struct stat st{};
        if (fstat(fd, &st) == -1) {
            close(fd);
            throw std::runtime_error("fstat failed");
        }

        file_size = st.st_size;

        data = mmap(nullptr, file_size, PROT_READ, MAP_PRIVATE, fd, 0);
        if (data == MAP_FAILED) {
            close(fd);
            throw std::runtime_error("mmap failed");
        }

        madvise(data, file_size, MADV_SEQUENTIAL);
    }

    ~PcapUtils() {
        if (data)
            munmap(data, file_size);
        if (fd != -1)
            close(fd);
    }

    size_t size() const {
        return file_size;
    }

    std::vector<PcapReaderParams> pcap_reader_params(uint32_t nr_threads,
                                                     uint8_t ipv4_bits,
                                                     uint8_t ipv6_bits,
                                                     bool mpls)
    {
        std::vector<uint64_t> boundaries;
        boundaries.reserve(nr_threads);
    
        uint64_t pkt_data_start_offset = sizeof(PcapGlobalHeader);
        uint64_t pkt_data_size = file_size - pkt_data_start_offset;
        uint64_t chunk_size = pkt_data_size / nr_threads;

        uint8_t* map_start_ptr = static_cast<uint8_t*>(data);

        uint8_t* ptr = map_start_ptr + pkt_data_start_offset;
        uint8_t* file_end = map_start_ptr + file_size;

        uint64_t curr_chunk_start_offset = pkt_data_start_offset;

        boundaries.push_back(curr_chunk_start_offset);

        while (ptr + sizeof(PcapRecordHeader) < file_end) {
            uint64_t offset = ptr - map_start_ptr;

            auto* hdr = reinterpret_cast<PcapRecordHeader*>(ptr);
            uint8_t* next = ptr + sizeof(PcapRecordHeader) + hdr->cap_len;

            if (next > file_end)
                break;

            if (offset >= curr_chunk_start_offset + chunk_size &&
                boundaries.size() < nr_threads)
                {
                    boundaries.push_back(offset);
                    curr_chunk_start_offset = offset;
                }

            ptr = next;
        }

        madvise(data, file_size, MADV_DONTNEED);

        boundaries.push_back(file_size);

        auto* pcap_hdr = reinterpret_cast<PcapGlobalHeader*>(map_start_ptr);

        PcapTimeUnit time_unit = 
            (pcap_hdr->magic == 0xa1b2c3d4 || pcap_hdr->magic == 0xd4c3b2a1)
            ? PcapTimeUnit::Microseconds
            : PcapTimeUnit::Nanoseconds;

        std::vector<PcapReaderParams> params;
        for (size_t i = 0; i < boundaries.size() - 1; ++i) {
            params.push_back({
                map_start_ptr + boundaries[i],
                map_start_ptr + boundaries[i + 1],
                time_unit,
                ipv4_bits,
                ipv6_bits,
                mpls
            });
        }

        return params;
    }

private:
    int fd{-1};
    void* data{nullptr};
    size_t file_size{0};
};
