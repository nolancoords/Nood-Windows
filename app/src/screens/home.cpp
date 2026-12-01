#include "screens.hpp"
#include "journey.hpp"
#include <QDateTime>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLocale>
#include <QDesktopServices>
#include <QMessageBox>
#include <QTimer>
#include <QUrl>

namespace screens {
namespace {

QString longDate(const QDate& date) {
    const int d = date.day();
    const char* suffix = (d / 10 == 1) ? "th" : d % 10 == 1 ? "st" : d % 10 == 2 ? "nd" : d % 10 == 3 ? "rd" : "th";
    const QLocale english(QLocale::English);
    return english.toString(date, "dddd, ") + QString::number(d) + suffix + english.toString(date, " MMMM");
}

}  // namespace

QWidget* home(MainWindow& nav, bool accessLost) {
    QVBoxLayout* body;
    auto* screen = ui::page(body);

    if (accessLost) {
        auto* card = new QFrame;
        card->setObjectName("card");
        auto* line = new QHBoxLayout(card);
        line->addWidget(ui::text("Nood lost access.\nTurn it back on."), 1);
        line->addWidget(ui::button("Turn it on", "primary", [&nav] { nav.showAccessLost(false); }));
        body->addWidget(card);
    }

    auto* ring = new ui::Ring(200);
    auto* day = ui::text(journey::label(), "muted");
    auto tick = [ring, day] {
        day->setText(journey::label());
        const QDateTime now = QDateTime::currentDateTime();
        ring->set(now.toString("h:mm AP").section(' ', 0, 0), longDate(now.date()), journey::progress());
    };
    tick();
    auto* timer = new QTimer(ring);
    QObject::connect(timer, &QTimer::timeout, ring, tick);
    timer->start(1000);

    body->addSpacing(16);
    body->addWidget(ring, 0, Qt::AlignHCenter);
    day->setAlignment(Qt::AlignCenter);
    body->addWidget(day);
    body->addSpacing(12);

    std::vector<QPushButton*> apps = {
        ui::row("Library", {}, [&nav] { nav.open(Screen::Library); }),
        ui::row("Prayer", {}, [&nav] { nav.open(Screen::PrayerRope); }),
        ui::row("Calendar"), ui::row("Maps"),
        ui::row("Mail", {}, [screen] {
            if (!QDesktopServices::openUrl(QUrl(QStringLiteral("mailto:"))))
                QMessageBox::warning(screen, "Mail unavailable",
                                     "Windows could not open the default email app.");
        }),
        ui::row("Notes", {}, [&nav] { nav.open(Screen::Notes); })};
    for (auto* app : apps) body->addWidget(app);

    auto* search = new QLineEdit;
    search->setPlaceholderText("Search");
    QObject::connect(search, &QLineEdit::textChanged, screen, [apps](const QString& q) {
        for (auto* app : apps) app->setVisible(app->accessibleName().contains(q, Qt::CaseInsensitive));
    });
    body->addStretch();
    body->addWidget(search);
    //icons->addStretch();
    //icons->addStretch();
    //body->addWidget(dock);
    return screen;
}

} 
