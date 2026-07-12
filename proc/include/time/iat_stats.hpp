#pragma once

#include "time/time.hpp"


struct IATStats {
    uint64_t count = 0;
    double mean = 0.0; // in nanoseconds
    double M2 = 0.0;   // in (nanoseconds)^2

    void reset() {
        count = 0;
        mean = 0.0;
        M2 = 0.0;
    }
};

namespace iat {
    
    inline void update(IATStats& s, DurationNs iat) {
        double x = iat.to_double();

        s.count++;
        double delta = x - s.mean;
        s.mean += delta / s.count;
        double delta2 = x - s.mean;
        s.M2 += delta * delta2;
    }


    inline IATStats merge(const IATStats& a, const IATStats& b) {
        if (a.count == 0) { return b; }
        if (b.count == 0) { return a; }

        IATStats out;

        const double count_a = static_cast<double>(a.count);
        const double count_b = static_cast<double>(b.count);
        const double count_total = count_a + count_b;

        const double delta = b.mean - a.mean;

        out.count = a.count + b.count;
        out.mean = a.mean + delta * (count_b / count_total);
        out.M2 = a.M2 + b.M2 + delta * delta * (count_a * count_b / count_total);

        return out;
    }

};
