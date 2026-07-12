#include "analysis_pipeline.hpp"
#include "config/config.hpp"
#include "config/config_parser.hpp"
#include "pcap/pcap_utils.hpp"

#include <iostream>
#include <iomanip>
#include <memory>
#include <vector>
#include <thread>
#include <sched.h>
#include <chrono>


bool debug = true;


void log(const std::string& msg) {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);

    std::cout << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S")
    << " | " << msg << std::endl;
}


uint32_t detect_threads()
{
    cpu_set_t set;
    if (sched_getaffinity(0, sizeof(set), &set) == 0) {
        return std::max<uint32_t>(1, CPU_COUNT(&set));
    }

    uint32_t hw = std::thread::hardware_concurrency();
    return hw ? hw : 1;
}


bool create_output_structure(const std::filesystem::path& base_dir, const Config& cfg)
{
    if (!cfg.flow.enabled && !cfg.windows.enabled) {
        std::cerr << "All analyses are disabled, output path not created" << std::endl;
        return false;
    }
    
    std::error_code ec;

    if (std::filesystem::exists(base_dir) && !std::filesystem::is_directory(base_dir)) {
        std::cerr << "Output path exists but is not a directory\n";
        return false;
    }

    if (!std::filesystem::create_directories(base_dir, ec) && ec) {
        std::cerr << "Failed to create output directory: " << ec.message() << "\n";
        return false;
    }

    if (cfg.flow.enabled)
        std::filesystem::create_directories(base_dir / "flow");

    if (cfg.windows.enabled)
        std::filesystem::create_directories(base_dir / "window");

    return true;
}


void export_window_schema(
                          const std::vector<WindowMetadata>& m,
                          const std::filesystem::path& output_dir
                          ) {
    std::ofstream meta(output_dir / "schema.json");

    meta << "{\n";
    meta << "  \"windows\": [\n";

    for (size_t i = 0; i < m.size(); i++) {
        meta << "    {\"id\": " << m[i].duration_id
        << ", \"duration\": \"" << m[i].duration_str << "\"}";
        if (i + 1 != m.size()) meta << ",";
        meta << "\n";
    }

    meta << "  ]\n}";    
}


int main(int argc, char* argv[])
{
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0]
        << " <pcap_file> " << "<config_file> " << "<output_directory>\n";
        return -1;
    }

    try {

        if (debug)
            log("Parsing config file");

        ConfigParser parser;
        Config cfg = parser.parse(argv[2]);


        if (debug)
            log("Creating output directories");

        std::filesystem::path output_dir = argv[3];
        if (!create_output_structure(output_dir, cfg))
            return -1;

        if (cfg.windows.enabled)
            export_window_schema(cfg.windows.window_metadata, output_dir);


        if (debug)
            log("Detecting threads");

        uint32_t nr_threads_avail = detect_threads();
        uint32_t nr_threads = cfg.nr_threads == 0 ? nr_threads_avail : cfg.nr_threads;

        if (debug) {
            std::cout << "\tAvailable threads: " << nr_threads_avail;
            std::cout << "\n\tUsed threads: " << nr_threads << std::endl;
        }


        PcapUtils utils(argv[1]);


        if (debug)
            log("Calculating thread parameters");

        std::vector<PcapReaderParams> params = utils.pcap_reader_params(
                                                                        nr_threads,     cfg.flow.ipv4_prefix, cfg.flow.ipv6_prefix, cfg.flow.use_mpls
                                                                        );

        std::vector<AnalysisPipeline> pipelines;
        std::vector<std::thread> threads;

        pipelines.reserve(nr_threads);
        threads.reserve(nr_threads);

        uint32_t tno = nr_threads;

        if (debug)
            log("Starting analysis");

        for (uint32_t i = 0; i < tno; ++i) {
            pipelines.emplace_back(cfg, params[i], output_dir, i);
            threads.emplace_back([&, i]() {
                pipelines[i].run();
            });
        }

        for (auto& t : threads) {
            t.join();
        }

        if (debug)
            log("Analysis completed");

        if (cfg.flow.enabled) {
            if (debug)
                log("Merging flows");
        
            for (uint32_t i = 1; i < tno; ++i)
                pipelines[0].merge_flows(pipelines[i]);
        
            if (debug)
                log("Flows merged");
        }

        if (debug)
            log("Writing to disk");

    
        pipelines[0].export_flows();

        if (debug)
            log("PCAP processing completed");

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
    
    return 0;
}
