#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace nood {

enum class CheckinStatus : std::uint8_t {
    NoTemptation,
    SomeTemptation,
    ManyTemptations,
    Fallen
};

struct DailyCheckinRecord {
    int journey_day;
    double journey_started_at;
    double timestamp;
    CheckinStatus status;
    std::optional<std::string> note;
};

enum class CheckinResult {
    Recorded,
    AlreadyCheckedIn,
    JourneyNotActive,
    InvalidStatus
};

struct DailyCheckinState {
    std::vector<DailyCheckinRecord> history;
    bool reset_on_fallen{true};
};

double currentUnixTimestamp();

CheckinResult dailyCheckin(
    DailyCheckinState& state,
    int journey_day,
    double journey_started_at,
    bool journey_active,
    CheckinStatus status,
    double timestamp = currentUnixTimestamp(),
    std::optional<std::string> note = std::nullopt
);

}  // namespace nood
