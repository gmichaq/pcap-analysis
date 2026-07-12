#pragma once

constexpr double NS_TO_SEC   = 1e-9;
constexpr double NS2_TO_SEC2 = 1e-18;


struct IATResult {
    double mean_sec;
    double var_sec;
};


inline IATResult finalize(const IATStats& s) {
    if (s.count == 0) return {0.0, 0.0};

    return {
        s.mean * NS_TO_SEC,
        (s.M2 / s.count) * NS2_TO_SEC2
    };
}
