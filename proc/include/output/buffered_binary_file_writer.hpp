#pragma once

#include <filesystem>
#include <vector>
#include <type_traits>
#include <stdexcept>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

#define CAPACITY(size) ((8 * 1024 * 1024) / (size))

template <typename R>
class BufferedBinaryFileWriter {
public:
    BufferedBinaryFileWriter(const std::filesystem::path& path,
                             size_t cap = CAPACITY(sizeof(R)))
    : capacity(cap)
    {
        static_assert(std::is_trivially_copyable_v<R>,
                      "R must be trivially copyable");

        std::filesystem::create_directories(path.parent_path());
        fd = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            throw std::runtime_error("Failed to open file");
        }
        buffer.reserve(capacity);
    }

    BufferedBinaryFileWriter(const BufferedBinaryFileWriter&) = delete;
    BufferedBinaryFileWriter& operator=(const BufferedBinaryFileWriter&) = delete;    

    BufferedBinaryFileWriter(BufferedBinaryFileWriter&& other) noexcept
    : fd(other.fd), buffer(std::move(other.buffer)), capacity(other.capacity)
    {
        other.fd = -1;
    }

    BufferedBinaryFileWriter& operator=(BufferedBinaryFileWriter&& other) noexcept {
        if (this != &other) {
            flush();
            if (fd >= 0) close(fd);

            fd = other.fd;
            buffer = std::move(other.buffer);
            capacity = other.capacity;

            other.fd = -1;
        }
        return *this;
    }    
    
    ~BufferedBinaryFileWriter() {
        flush();
        if (fd >= 0) close(fd);
    }

    void write(const R& r) {
        buffer.push_back(r);

        if (buffer.size() == capacity) {
            flush();
        }
    }

private:
    int fd;
    std::vector<R> buffer;
    size_t capacity;

    void flush() {
        if (buffer.empty())
            return;

        const char* data = reinterpret_cast<const char*>(buffer.data());
        size_t total_bytes = buffer.size() * sizeof(R);

        size_t written = 0;
        while (written < total_bytes) {
            ssize_t ret = ::write(fd, data + written, total_bytes - written);
            if (ret <= 0) {
                int e = errno;
                throw std::runtime_error(
                                         std::string("write() failed - ") + strerror(e)
                                         );
            }
            written += ret;
        }

        buffer.clear();
    }
};
