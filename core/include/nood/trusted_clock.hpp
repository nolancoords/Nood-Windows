#pragma once
#include <string>

// Port of NoodCore/TrustedClock.swift (without the findings log or network sync yet).
// No Windows or Qt headers belong anywhere in core/.
namespace nood {

struct ClockReading {
    double wall;       // seconds since the Unix epoch
    double monotonic;  // seconds since boot, including sleep
    std::string boot;  // changes on every restart
};

class TrustedClock {
public:
    static constexpr double kTolerance = 120.0;
    static constexpr double kMaxUnverifiedGap = 3 * 86400.0;

    explicit TrustedClock(ClockReading start);
    void observe(const ClockReading& now);
    double elapsed() const { return elapsed_; }

private:
    double elapsed_ = 0;
    ClockReading last_;
};

}  // namespace nood
