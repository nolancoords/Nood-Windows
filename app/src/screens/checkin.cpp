#include "screens.hpp"
#include "journey.hpp"
#include <nood/checkin.hpp>
#include <QButtonGroup>
#include <QDateTime>
#include <QDebug>
#include <QPlainTextEdit>
#include <QSettings>
#include <algorithm>

namespace screens {
namespace {

QString statusName(nood::CheckinStatus status) {
    switch (status) {
        case nood::CheckinStatus::NoTemptation: return "No temptation";
        case nood::CheckinStatus::SomeTemptation: return "Some temptation";
        case nood::CheckinStatus::ManyTemptations: return "Many temptations";
        case nood::CheckinStatus::Fallen: return "Fallen";
    }
    return "Unknown";
}

bool validStatus(int value) {
    return value >= static_cast<int>(nood::CheckinStatus::NoTemptation) &&
           value <= static_cast<int>(nood::CheckinStatus::Fallen);
}

nood::DailyCheckinState loadHistory(QSettings& settings) {
    nood::DailyCheckinState state;
    const int count = settings.beginReadArray("checkin/history");
    for (int i = 0; i < count; ++i) {
        settings.setArrayIndex(i);
        bool statusOk = false;
        const int status = settings.value("status", -1).toInt(&statusOk);
        if (!statusOk || !validStatus(status)) {
            qWarning() << "Ignoring invalid saved check-in at index" << i;
            continue;
        }

        std::optional<std::string> note;
        if (settings.value("has_note", false).toBool()) {
            const QByteArray text = settings.value("note").toString().toUtf8();
            note = std::string(text.constData(), static_cast<std::size_t>(text.size()));
        }
        state.history.push_back({
            settings.value("journey_day", 0).toInt(),
            settings.value("journey_started_at", 0.0).toDouble(),
            settings.value("timestamp", 0.0).toDouble(),
            static_cast<nood::CheckinStatus>(status),
            std::move(note)
        });
    }
    settings.endArray();
    return state;
}

bool saveHistory(QSettings& settings, const nood::DailyCheckinState& state, bool resetJourney) {
    settings.beginWriteArray("checkin/history", static_cast<int>(state.history.size()));
    for (int i = 0; i < static_cast<int>(state.history.size()); ++i) {
        const auto& record = state.history[static_cast<std::size_t>(i)];
        settings.setArrayIndex(i);
        settings.setValue("journey_day", record.journey_day);
        settings.setValue("journey_started_at", record.journey_started_at);
        settings.setValue("timestamp", record.timestamp);
        settings.setValue("status", static_cast<int>(record.status));
        settings.setValue("has_note", record.note.has_value());
        if (record.note) {
            settings.setValue("note", QString::fromUtf8(
                record.note->data(), static_cast<int>(record.note->size())));
        }
    }
    settings.endArray();
    if (resetJourney) journey::resetAfterFall(settings);
    settings.sync();
    return settings.status() == QSettings::NoError;
}

bool hasCheckinForDay(const nood::DailyCheckinState& state, int day, qint64 journeyStartedAt) {
    return std::any_of(state.history.cbegin(), state.history.cend(),
                       [day, journeyStartedAt](const auto& record) {
        return record.journey_day == day && record.journey_started_at == journeyStartedAt;
    });
}

}  // namespace

QWidget* checkIn(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", "Daily check-in");

    auto* settings = new QSettings("Nood", "Nood", screen);
    auto state = loadHistory(*settings);
    const int currentDay = journey::day();
    const qint64 journeyStartedAt = journey::startedAt();
    const bool alreadyCheckedIn = hasCheckinForDay(state, currentDay, journeyStartedAt);

    auto* dayLabel = ui::text(journey::label(), "muted");
    body->addWidget(dayLabel);
    body->addWidget(ui::text("How has today been?", "heading"));

    auto* choices = new QButtonGroup(screen);
    const std::pair<const char*, nood::CheckinStatus> options[] = {
        {"No temptation", nood::CheckinStatus::NoTemptation},
        {"Some temptation", nood::CheckinStatus::SomeTemptation},
        {"Many temptations", nood::CheckinStatus::ManyTemptations},
        {"Fallen", nood::CheckinStatus::Fallen}
    };
    for (const auto& option : options) {
        auto* button = ui::button(option.first, "choice");
        button->setCheckable(true);
        choices->addButton(button, static_cast<int>(option.second));
        body->addWidget(button);
    }

    body->addWidget(ui::text("Note (optional)", "muted"));
    auto* note = new QPlainTextEdit;
    note->setPlaceholderText("Add a note...");
    note->setMaximumHeight(110);
    body->addWidget(note);

    auto* message = ui::text({}, "muted");
    body->addWidget(message);
    auto* submit = ui::button("Save check-in", "primary");
    body->addWidget(submit);

    if (!journey::active()) {
        message->setText("Your 90-day journey is complete.");
        submit->setEnabled(false);
    } else if (alreadyCheckedIn) {
        for (const auto& record : state.history) {
            if (record.journey_day == currentDay &&
                record.journey_started_at == journeyStartedAt) {
                message->setText(QString("Already checked in: %1").arg(statusName(record.status)));
                break;
            }
        }
        submit->setEnabled(false);
    }
    if (!journey::active() || alreadyCheckedIn) {
        for (auto* button : choices->buttons()) button->setEnabled(false);
        note->setEnabled(false);
    }

    QObject::connect(submit, &QPushButton::clicked, screen,
                     [settings, state, choices, note, message, submit, dayLabel] {
        const int selected = choices->checkedId();
        if (!validStatus(selected)) {
            message->setText("Choose a check-in status first.");
            return;
        }

        const auto status = static_cast<nood::CheckinStatus>(selected);
        const bool resetJourney = status == nood::CheckinStatus::Fallen && state.reset_on_fallen;
        auto updated = state;
        const auto result = nood::dailyCheckin(
            updated, journey::day(), journey::startedAt(), journey::active(), status,
            nood::currentUnixTimestamp(),
            note->toPlainText().isEmpty()
                ? std::nullopt
                : std::optional<std::string>(note->toPlainText().toUtf8().toStdString()));

        if (result == nood::CheckinResult::AlreadyCheckedIn) {
            message->setText("You have already checked in for this journey day.");
            submit->setEnabled(false);
            return;
        }
        if (result == nood::CheckinResult::JourneyNotActive) {
            message->setText("Your 90-day journey is complete.");
            submit->setEnabled(false);
            return;
        }
        if (result != nood::CheckinResult::Recorded) {
            message->setText("That check-in status is invalid.");
            return;
        }
        if (!saveHistory(*settings, updated, resetJourney)) {
            message->setText("Could not save your check-in. Please try again.");
            return;
        }

        message->setText(resetJourney
                             ? "Saved. Your journey restarted at Day 0."
                             : "Check-in saved.");
        dayLabel->setText(journey::label());
        submit->setEnabled(false);
        for (auto* button : choices->buttons()) button->setEnabled(false);
        note->setEnabled(false);
    });

    body->addStretch();
    if (!state.history.empty()) {
        body->addWidget(ui::text("Recent check-ins", "heading"));
        const int first = std::max(0, static_cast<int>(state.history.size()) - 5);
        for (int i = static_cast<int>(state.history.size()) - 1; i >= first; --i) {
            const auto& record = state.history[static_cast<std::size_t>(i)];
            const QString date = QDateTime::fromSecsSinceEpoch(
                static_cast<qint64>(record.timestamp)).toLocalTime().toString("MMM d");
            body->addWidget(ui::text(
                QString("%1 · Day %2 · %3").arg(date).arg(record.journey_day)
                    .arg(statusName(record.status)), "muted"));
            if (record.note && !record.note->empty())
                body->addWidget(ui::text(QString::fromUtf8(
                    record.note->data(), static_cast<int>(record.note->size())), "serif"));
        }
    }
    return screen;
}

}  // namespace screens
