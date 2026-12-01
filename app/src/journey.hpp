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
    if (!s.contains("start")) s.setValue("start", QDateTime::currentSecsSinceEpoch());
}

inline qint64 elapsed() {
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const qint64 began = QSettings("Nood", "Nood").value("start", now).toLongLong();
    return std::clamp<qint64>(now - began, 0, kDays * kDay);
}

inline int day() { return static_cast<int>(std::min<qint64>(kDays, elapsed() / kDay + 1)); }
inline double progress() { return double(elapsed()) / (kDays * kDay); }
inline QString label() { return QString("Day %1 of %2").arg(day()).arg(kDays); }

}  // namespace journey
