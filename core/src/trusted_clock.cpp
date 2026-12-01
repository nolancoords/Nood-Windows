#include "nood/trusted_clock.hpp"
#include <algorithm>
#include <utility>

namespace nood {

TrustedClock::TrustedClock(ClockReading start) : last_(std::move(start)) {}

void TrustedClock::observe(const ClockReading& now) {
    if (now.boot == last_.boot && now.monotonic >= last_.monotonic) {
        // Same boot: only the monotonic clock counts.
        elapsed_ += now.monotonic - last_.monotonic;
    } else {
        // Restarted: trust the wall clock, but only up to a cap.
        const double since_boot = std::max(0.0, now.monotonic);
        const double gap = std::max(since_boot, now.wall - last_.wall);
        elapsed_ += std::min(gap, since_boot + kMaxUnverifiedGap);
    }
    last_ = now;
}

}  // namespace nood
