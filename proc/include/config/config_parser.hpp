#pragma once

#include "config/config.hpp"

#include <iostream>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <cctype>
#include <algorithm>
#include <unordered_map>

class ConfigParser {
public:
    Config parse(const std::string& filename) {
        std::ifstream file(filename);
        if (!file)
            throw std::runtime_error("Failed to open config file: " + filename);

        Config config;

        std::string line;
        std::string section;
        bool concurrency_seen = false;
        bool flow_seen = false;
        bool windows_seen = false;


        size_t line_no = 0;
        while (std::getline(file, line)) {
            ++line_no;

            strip_comment(line);
            trim(line);

            if (line.empty())
                continue;

            if (is_section(line)) {
                section = parse_section(line, line_no);

                if (section == "concurrency") {
                    if (concurrency_seen)
                        error(line_no, "Duplicate [concurrency] section");
                    concurrency_seen = true;
                }
                else if (section == "flow") {
                    if (flow_seen)
                        error(line_no, "Duplicate [flow] section");
                    flow_seen = true;
                }
                else if (section == "windows") {
                    if (windows_seen)
                        error(line_no, "Duplicate [windows] section");
                    windows_seen = true;
                }
                else {
                    error(line_no, "Unknown section [" + section + "]");
                }
                continue;
            }

            auto [key, value] = parse_key_value(line, line_no);

            if (section == "concurrency") {
                if (key == "threads") {
                    config.nr_threads = parse_int(value, line_no);
                } else {
                    error(line_no, "Unknown key in [concurrency]: " + key);
                }
            }
            else if (section == "flow") {
                if (key == "enabled") {
                    config.flow.enabled = parse_bool(value, line_no);
                } else if (key == "timeout") {
                    config.flow.timeout_ns = parse_duration(value, line_no);
                } else if (key == "ipv4_prefix") {
                    config.flow.ipv4_prefix = parse_int(value, line_no);
                } else if (key == "ipv6_prefix") {
                    config.flow.ipv6_prefix = parse_int(value, line_no);
                } else if (key == "use_mpls") {
                    config.flow.use_mpls = parse_bool(value, line_no);
                } else {
                    error(line_no, "Unknown key in [flow]: " + key);
                }
            }
            else if (section == "windows") {
                if (key == "enabled") {
                    config.windows.enabled = parse_bool(value, line_no);
                } else if (key == "durations") {
                    config.windows.window_metadata = parse_duration_list(value, line_no);
                } else {
                    error(line_no, "Unknown key in [windows]: " + key);
                }
            }
            else {
                error(line_no, "Key-value pair outside of any section");
            }
        }

        validate(config);
        return config;
    }

private:
    // ---------- Parsing helpers ----------

    static void strip_comment(std::string& s) {
        auto pos = s.find('#');
        if (pos != std::string::npos)
            s.erase(pos);
    }

    static void trim(std::string& s) {
        auto not_space = [](unsigned char c) { return !std::isspace(c); };

        s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
        s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    }

    static bool is_section(const std::string& s) {
        return s.size() >= 3 && s.front() == '[' && s.back() == ']';
    }

    static std::string parse_section(const std::string& s, size_t line_no) {
        if (!is_section(s))
            error(line_no, "Invalid section header");

        return s.substr(1, s.size() - 2);
    }

    static std::pair<std::string, std::string>
    parse_key_value(const std::string& s, size_t line_no) {
        auto pos = s.find('=');
        if (pos == std::string::npos)
            error(line_no, "Expected key=value");

        std::string key = s.substr(0, pos);
        std::string value = s.substr(pos + 1);

        trim(key);
        trim(value);

        if (key.empty() || value.empty())
            error(line_no, "Empty key or value");

        return {key, value};
    }

    static bool parse_bool(const std::string& s, size_t line_no) {
        if (s == "true" || s == "1" || s == "yes")
            return true;
        if (s == "false" || s == "0" || s == "no")
            return false;

        error(line_no, "Invalid boolean: " + s);
        return false;
    }

    static int parse_int(const std::string& s, size_t line_no) {
        try {
            int v = std::stoi(s);
            return v;
        } catch (...) {
            error(line_no, "Invalid integer value: " + s);
        }
        return 0;
    }

    static uint64_t parse_duration(const std::string& s, size_t line_no) {
        static const std::unordered_map<std::string, uint64_t> factors = {
            {"s",  1'000'000'000ULL},
            {"ms", 1'000'000ULL},
            {"us", 1'000ULL},
            {"ns", 1ULL}
        };

        try {
            size_t i = 0;
            while (i < s.size() && isdigit(s[i]))
                ++i;

            if (i == 0)
                throw std::invalid_argument("");

            uint64_t value = std::stoull(s.substr(0, i));

            return factors.at(s.substr(i)) * value;
        } catch (...) {
            error(line_no, "Invalid duration format: " + s);
        }
    }

    static std::vector<WindowMetadata> parse_duration_list(const std::string& s, size_t line_no) {
        std::vector<WindowMetadata> result;
        std::istringstream iss(s);
        std::string token;

        uint64_t id = 0;
        while (std::getline(iss, token, ',')) {
            trim(token);
            try {
                WindowMetadata m;
                m.duration_id = id++;
                m.duration_ns = parse_duration(token, line_no);
                std::memcpy(m.duration_str, token.data(), token.size());
                m.duration_str[token.size()] = '\0';
                result.push_back(m);
            } catch (...) {
                error(line_no, "Invalid duration in list: " + token);
            }
        }

        if (result.empty())
            error(line_no, "Empty window duration list");

        return result;
    }

    // ---------- Validation ----------

    static void validate(const Config& cfg) {
        validate_threads(cfg.nr_threads);
        validate_flow(cfg.flow);
        validate_windows(cfg.windows);
    }

    static void validate_threads(int nr_threads) {
        if (nr_threads < 0) {
            throw std::runtime_error(
                                     "Invalid number of threads (must be >= 0)"
                                     );
        }
    }

    static void validate_flow(const FlowConfig& fcfg) {
        if (!fcfg.enabled)
            return;
    
        if (fcfg.timeout_ns <= 0) {
            throw std::runtime_error(
                                     "Invalid flow timeout (must be > 0.0)"
                                     );
        }
    
        if (fcfg.ipv4_prefix < 0 || fcfg.ipv4_prefix > 32) {
            throw std::runtime_error(
                                     "Invalid IPv4 prefix (must be in [0, 32])"
                                     );
        }

        if (fcfg.ipv6_prefix < 0 || fcfg.ipv6_prefix > 128) {
            throw std::runtime_error(
                                     "Invalid IPv6 prefix (must be in [0, 128])"
                                     );
        }
    }

    static void validate_windows(const WindowConfig& wcfg) {
        if (!wcfg.enabled)
            return;
    
        for (const auto& meta : wcfg.window_metadata) {
            if (meta.duration_ns <= 0)
                throw std::runtime_error(
                                         "Invalid duration (must be > 0)"
                                         );
        }
    }


    [[noreturn]] static void error(size_t line_no, const std::string& msg) {
        throw std::runtime_error(
                                 "Config error at line " + std::to_string(line_no) + ": " + msg
                                 );
    }
};
