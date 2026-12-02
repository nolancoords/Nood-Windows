#include "nood/trusted_clock.hpp"
#include "nood/checkin.hpp"
#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)

int main() {
    using nood::TrustedClock;
    {   // Moving the wall clock forward earns nothing within one boot.
        TrustedClock c({1000, 10, "a"});
        c.observe({1000 + 90 * 86400.0, 70, "a"});
        CHECK(c.elapsed() == 60);
    }
    {   // A long gap across a restart is capped.
        TrustedClock c({1000, 10, "a"});
        c.observe({1000 + 90 * 86400.0, 30, "b"});
        CHECK(c.elapsed() == 30 + TrustedClock::kMaxUnverifiedGap);
    }
    {   // Moving the wall clock back cannot subtract time.
        TrustedClock c({100000, 10, "a"});
        c.observe({0, 30, "b"});
        CHECK(c.elapsed() == 30);
    }
    {
        nood::DailyCheckinState state;
        CHECK(nood::dailyCheckin(state, 1, 1000.0, true, nood::CheckinStatus::SomeTemptation,
                                 1234.0, std::string("rough day")) == nood::CheckinResult::Recorded);
        CHECK(state.history.size() == 1);
        CHECK(state.history.front().journey_day == 1);
        CHECK(state.history.front().note == std::optional<std::string>("rough day"));
        CHECK(nood::dailyCheckin(state, 1, 1000.0, true, nood::CheckinStatus::NoTemptation) ==
              nood::CheckinResult::AlreadyCheckedIn);
        CHECK(nood::dailyCheckin(state, 1, 2000.0, true, nood::CheckinStatus::Fallen) ==
              nood::CheckinResult::Recorded);
        CHECK(nood::dailyCheckin(state, 2, 1000.0, false, nood::CheckinStatus::Fallen) ==
              nood::CheckinResult::JourneyNotActive);
        CHECK(nood::dailyCheckin(state, 2, 1000.0, true, static_cast<nood::CheckinStatus>(255)) ==
              nood::CheckinResult::InvalidStatus);
    }
    std::puts("core tests passed");
}
