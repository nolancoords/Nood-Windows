#include "nood/trusted_clock.hpp"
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
    std::puts("core tests passed");
}
