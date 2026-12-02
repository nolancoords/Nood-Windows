#pragma once
#include <QDateTime>
#include <QSettings>
#include <QString>
#include <algorithm>

// Temporary: the app keeps the start time itself. The service should own this later.
namespace journey {

constexpr int kDays = 90;
constexpr qint64 kDay = 86400;

// Records the start once. Running setup again does not reset it.
inline void start() {
    QSettings s("Nood", "Nood");
    if (!s.contains("start")) {
        s.setValue("start", QDateTime::currentSecsSinceEpoch());
        s.setValue("days_reset", false);
    }
}

inline void resetAfterFall(QSettings& settings) {
    settings.setValue("start", QDateTime::currentSecsSinceEpoch());
    settings.setValue("days_reset", true);
}

inline bool startNextJourney() {
    QSettings settings("Nood", "Nood");
    settings.setValue("start", QDateTime::currentSecsSinceEpoch());
    settings.setValue("days_reset", true);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

inline qint64 startedAt() {
    return QSettings("Nood", "Nood").value("start", QDateTime::currentSecsSinceEpoch()).toLongLong();
}

#ifdef NOOD_DEV_TOOLS
inline bool completeForTesting() {
    QSettings s("Nood", "Nood");
    s.setValue("start", QDateTime::currentSecsSinceEpoch() - kDays * kDay);
    s.sync();
    return s.status() == QSettings::NoError;
}
#endif

inline qint64 elapsed() {
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const qint64 began = startedAt();
    return std::clamp<qint64>(now - began, 0, kDays * kDay);
}

inline bool active() { return elapsed() < kDays * kDay; }
inline int day() {
    const qint64 offset = QSettings("Nood", "Nood").value("days_reset", false).toBool() ? 0 : 1;
    return static_cast<int>(std::min<qint64>(kDays, elapsed() / kDay + offset));
}
inline double progress() { return double(elapsed()) / (kDays * kDay); }
inline QString label() { return QString("Day %1 of %2").arg(day()).arg(kDays); }

}  // namespace journey
