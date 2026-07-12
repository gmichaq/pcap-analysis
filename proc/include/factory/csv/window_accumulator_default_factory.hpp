#pragma once

#include "domain/packet.hpp"
#include "event/event_sink.hpp"
#include "output/csv_window_formatter.hpp"
#include "output/csv_file_writer.hpp"
#include "window/window_accumulator.hpp"

#include <memory>
#include <format>

using WindowCsvFileWriter = CsvFileWriter<WindowResult, CsvWindowFormatter>;
using DefaultWindowAccumulator = WindowAccumulator<WindowCsvFileWriter>;

class WindowAccumulatorDefaultFactory {
public:
    static std::unique_ptr<EventSink<Packet>> create(
        uint64_t duration_ns,
        const std::filesystem::path& output_dir,
        size_t tid
    ) {
        return std::make_unique<DefaultWindowAccumulator>(
            duration_ns,
            WindowCsvFileWriter(output_dir / "window" / create_filename(duration_ns, tid)),
            tid
        );
    }

private:
    static std::string create_filename(uint64_t duration_ns, size_t tid) {
        uint64_t duration = duration_ns;
        std::string suffix;
    
        if (duration >= 1'000'000'000ULL) {      // seconds
            duration /= 1'000'000'000ULL;
            suffix = "s";
        } else if (duration >= 1'000'000ULL) {   // miliseconds
            duration /= 1'000'000ULL;
            suffix = "ms";
        } else if (duration >= 1'000ULL) {       // microseconds
            duration /= 1'000ULL;
            suffix = "us";
        } else { // nanoseconds
            suffix = "ns";
        }

        auto duration_str = trim(std::to_string(duration));
        return std::format("window_duration={}{}_tid={}.csv", duration_str, suffix, tid);
    }

    
    static std::string trim(std::string s) {
        if (auto pos = s.find('.'); pos != std::string::npos) {
            while (!s.empty() && s.back() == '0')
                s.pop_back();
            if (!s.empty() && s.back() == '.')
                s.pop_back();
        }
        return s;
    }
};


