#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>
#include <chrono> 
#include <iostream>
namespace journey {

using TimeInterval = double;
using Timestamp = double; // Unix epoch seconds

enum class Phase : std::uint8_t {
    Active,
    Complete
};

enum class Authorization : std::uint8_t {
    NotDetermined,
    Denied,
    Approved
};

enum class JourneyEventKind : std::uint8_t {
    Committed,
    Reinstalled,
    TimeCorrected,
    ClockMovedForward,
    ClockMovedBack,
    LongGapCapped,
    AccessRevoked,
    AccessRestored,
    Completed
};

struct JourneyEvent {
    JourneyEventKind kind;
    Timestamp at;
    std::optional<TimeInterval> seconds;
};

struct LockSettings {
    // Define project-specific lock configuration fields here.
    bool operator==(const LockSettings&) const = default;
};

struct LockPolicy {
    LockSettings settings;
    bool operator==(const LockPolicy&) const = default;

    static LockPolicy lock(const LockSettings& settings) {
        return LockPolicy{settings};
    }
};

struct ClockReading {
    Timestamp wall;
    TimeInterval uptime; // Monotonic/uptime seconds if tracked by TrustedClock
};

enum class ClockFindingKind : std::uint8_t {
    Restarted,
    MovedForward,
    MovedBack,
    GapCapped,
    Corrected
};

struct ClockFinding {
    ClockFindingKind kind;
    TimeInterval seconds{0.0};
};

class TrustedClock {
public:
    static constexpr TimeInterval kTolerance = 1.0;

    TimeInterval elapsed{0.0};

    explicit TrustedClock(const ClockReading& start, TimeInterval initial_elapsed = 0.0)
        : elapsed(initial_elapsed), last_reading_(start) {}

    std::vector<ClockFinding> observe(const ClockReading& reading) {
        std::vector<ClockFinding> findings;
        if (reading.uptime < last_reading_.uptime) {
            findings.push_back({ClockFindingKind::Restarted, 0.0});
        }
        const TimeInterval wall_delta = reading.wall - last_reading_.wall;
        if (wall_delta > 0.0) {
            elapsed += wall_delta;
        } else if (wall_delta < -kTolerance) {
            findings.push_back({ClockFindingKind::MovedBack, -wall_delta});
        }
        last_reading_ = reading;
        return findings;
    }

    std::vector<ClockFinding> sync(Timestamp network, Timestamp start, const ClockReading& reading) {
        auto findings = observe(reading);
        const TimeInterval expected_elapsed = std::max(0.0, network - start);
        const TimeInterval diff = expected_elapsed - elapsed;
        if (std::abs(diff) > kTolerance) {
            elapsed = expected_elapsed;
            findings.push_back({ClockFindingKind::Corrected, diff});
        }
        return findings;
    }

private:
    ClockReading last_reading_;
};

struct JourneyMarker {
    std::string id;
    Timestamp started_at;
    Timestamp ends_at;
    int days;
    LockSettings settings;
    bool days_reset{false};

    bool operator==(const JourneyMarker&) const = default;
};

struct Journey {
    static constexpr int kDefaultDays = 30;
    static constexpr TimeInterval kDay = 86400.0;

    std::string id;
    Timestamp started_at{0.0};
    bool start_verified{false};
    int days{kDefaultDays};
    LockSettings settings;
    TrustedClock clock;
    bool days_reset{false};
    bool access_lost{false};
    std::optional<Timestamp> completed_at;
    std::vector<JourneyEvent> events;

    TimeInterval length() const noexcept {
        return static_cast<TimeInterval>(days) * kDay;
    }

    Timestamp ends_at() const noexcept {
        return started_at + length();
    }

    bool is_complete() const noexcept {
        return completed_at.has_value();
    }

    JourneyEvent log(JourneyEventKind kind, Timestamp at, std::optional<TimeInterval> seconds = std::nullopt) {
        JourneyEvent event{kind, at, seconds};
        events.push_back(event);
        return event;
    }
};

struct JourneyStatus {
    Phase phase;
    int day;
    int days;
    double progress;
    TimeInterval remaining;
    bool days_reset{false};

    bool operator==(const JourneyStatus&) const = default;
};

struct ApplyPolicy {
    LockPolicy policy;
    friend bool operator==(const ApplyPolicy&) const = default;
};

struct ClearPolicy {
    friend bool operator==(const ClearPolicy&) const = default;
};

using PolicyAction = std::variant<ApplyPolicy, ClearPolicy>;

struct Refresh {
    JourneyStatus status;
    PolicyAction action;
    std::vector<JourneyEvent> events;
};
struct SetupRoute {
    friend bool operator==(const SetupRoute&, const SetupRoute&) = default;
};

struct ActiveRoute {
    friend bool operator==(const ActiveRoute&, const ActiveRoute&) = default;
};

struct CompleteRoute {
    friend bool operator==(const CompleteRoute&, const CompleteRoute&) = default;
};

struct RestoreRoute {
    JourneyMarker marker;
    friend bool operator==(const RestoreRoute&, const RestoreRoute&) = default;
};

using LaunchRoute = std::variant<SetupRoute, ActiveRoute, CompleteRoute, RestoreRoute>;

class JourneyEngine {
public:
    static Journey start(
        const LockSettings& settings,
        const ClockReading& reading,
        std::optional<Timestamp> network,
        int days = Journey::kDefaultDays
    ) {
        Journey journey{
            /* id */ "",
            /* started_at */ network.value_or(reading.wall),
            /* start_verified */ network.has_value(),
            /* days */ days,
            /* settings */ settings,
            /* clock */ TrustedClock(reading)
        };
        journey.log(JourneyEventKind::Committed, journey.started_at);
        return journey;
    }

    // The Keychain marker outlives a delete. Rebuild from it and count from
    // the wall clock until the next network sync corrects it.
    static Journey restore(const JourneyMarker& marker, const ClockReading& reading) {
        const TimeInterval elapsed = std::max(0.0, reading.wall - marker.started_at);
        Journey journey{
            /* id */ marker.id,
            /* started_at */ marker.started_at,
            /* start_verified */ true,
            /* days */ marker.days,
            /* settings */ marker.settings,
            /* clock */ TrustedClock(reading, elapsed),
            /* days_reset */ marker.days_reset
        };
        journey.log(JourneyEventKind::Reinstalled, reading.wall);
        return journey;
    }

    static LaunchRoute route(
        const std::optional<Journey>& journey,
        const std::optional<JourneyMarker>& marker,
        Timestamp now
    ) {
        if (journey.has_value()) {
            if (journey->is_complete()) {
                return CompleteRoute{};
            }
            return ActiveRoute{};
        }
        if (marker.has_value() && now < marker->ends_at) {
            return RestoreRoute{*marker};
        }
        return SetupRoute{};
    }
    }

    static JourneyStatus status(const Journey& journey) {
        const TimeInterval length = journey.length();
        const bool complete = journey.is_complete() || journey.clock.elapsed >= length;
        const TimeInterval elapsed = std::clamp(journey.clock.elapsed, 0.0, length);
        const int day_offset = journey.days_reset ? 0 : 1;
        const int day = complete
            ? journey.days
            : std::min(journey.days, static_cast<int>(elapsed / Journey::kDay) + day_offset);

        const double progress = length > 0.0
            ? (complete ? 1.0 : (elapsed / length))
            : 1.0;

        return JourneyStatus{
            /* phase */ complete ? Phase::Complete : Phase::Active,
            /* day */ day,
            /* days */ journey.days,
            /* progress */ progress,
            /* remaining */ complete ? 0.0 : (length - elapsed),
            /* days_reset */ journey.days_reset
        };
    }

    // authorization std::nullopt means unknown, as in an extension: access isn't judged.
    static Refresh refresh(
        Journey& journey,
        const ClockReading& reading,
        std::optional<Timestamp> network = std::nullopt,
        std::optional<Authorization> authorization = std::nullopt
    ) {
        if (journey.is_complete()) {
            return Refresh{status(journey), ClearPolicy{}, {}};
        }

        std::vector<JourneyEvent> events;
        std::vector<ClockFinding> findings;

        if (network.has_value() && !journey.start_verified) {
            findings = journey.clock.observe(reading);
            const Timestamp corrected = *network - journey.clock.elapsed;
            const TimeInterval shift = corrected - journey.started_at;
            journey.started_at = corrected;
            journey.start_verified = true;
            if (std::abs(shift) > TrustedClock::kTolerance) {
                events.push_back(journey.log(JourneyEventKind::TimeCorrected, reading.wall, shift));
            }
        } else if (network.has_value() && *network >= journey.started_at) {
            findings = journey.clock.sync(*network, journey.started_at, reading);
        } else {
            findings = journey.clock.observe(reading);
        }

        for (const auto& finding : findings) {
            switch (finding.kind) {
                case ClockFindingKind::Restarted:
                    break;
                case ClockFindingKind::MovedForward:
                    events.push_back(journey.log(JourneyEventKind::ClockMovedForward, reading.wall, finding.seconds));
                    break;
                case ClockFindingKind::MovedBack:
                    events.push_back(journey.log(JourneyEventKind::ClockMovedBack, reading.wall, finding.seconds));
                    break;
                case ClockFindingKind::GapCapped:
                    events.push_back(journey.log(JourneyEventKind::LongGapCapped, reading.wall, finding.seconds));
                    break;
                case ClockFindingKind::Corrected:
                    events.push_back(journey.log(JourneyEventKind::TimeCorrected, reading.wall, finding.seconds));
                    break;
            }
        }

        if (authorization.has_value()) {
            if (*authorization != Authorization::Approved && !journey.access_lost) {
                journey.access_lost = true;
                events.push_back(journey.log(JourneyEventKind::AccessRevoked, reading.wall));
            } else if (*authorization == Authorization::Approved && journey.access_lost) {
                journey.access_lost = false;
                events.push_back(journey.log(JourneyEventKind::AccessRestored, reading.wall));
            }
        }

        if (journey.clock.elapsed >= journey.length()) {
            const Timestamp end_ts = journey.ends_at();
            journey.completed_at = end_ts;
            events.push_back(journey.log(JourneyEventKind::Completed, end_ts));
            return Refresh{status(journey), ClearPolicy{}, std::move(events)};
        }

        return Refresh{
            status(journey),
            ApplyPolicy{LockPolicy::lock(journey.settings)},
            std::move(events)
        };
    }
};

} // namespace journey