#include "nood/checkin.hpp"
#include <chrono>
#include <utility>

namespace nood {

double currentUnixTimestamp() {
    const auto now = std::chrono::system_clock::now();
    return std::chrono::duration<double>(now.time_since_epoch()).count();
}

CheckinResult dailyCheckin(
    DailyCheckinState& state,
    int journey_day,
    double journey_started_at,
    bool journey_active,
    CheckinStatus status,
    double timestamp,
    std::optional<std::string> note
) {
    switch (status) {
        case CheckinStatus::NoTemptation:
        case CheckinStatus::SomeTemptation:
        case CheckinStatus::ManyTemptations:
        case CheckinStatus::Fallen:
            break;
        default:
            return CheckinResult::InvalidStatus;
    }

    if (!journey_active) return CheckinResult::JourneyNotActive;
    for (const auto& entry : state.history)
        if (entry.journey_day == journey_day &&
            entry.journey_started_at == journey_started_at)
            return CheckinResult::AlreadyCheckedIn;

    state.history.push_back({journey_day, journey_started_at, timestamp, status, std::move(note)});
    return CheckinResult::Recorded;
}

}  // namespace nood
