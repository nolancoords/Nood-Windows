#include "screens.hpp"
#include "journey.hpp"
#include <QLineEdit>

namespace screens {

QWidget* library(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "✕", "Library");

    auto* search = new QLineEdit;
    search->setPlaceholderText("Search the Bible and prayers");
    body->addWidget(search);

    std::vector<QPushButton*> rows;
    std::vector<QLabel*> headers;
    auto header = [&](const QString& name) {
        auto* h = ui::text(name, "muted");
        headers.push_back(h);
        body->addSpacing(8);
        body->addWidget(h);
    };
    auto add = [&](const QString& name, const QString& detail = {}, std::function<void()> go = {}) {
        rows.push_back(ui::row(name, detail, std::move(go)));
        body->addWidget(rows.back());
    };

    header(QString("Today · ") + journey::label());
    add("John 3", {}, [&nav] { nav.open(Screen::John3); });
    add("Psalm 50", {}, [&nav] { nav.open(Screen::PrayerText, "psalm-50"); });
    add("Acts 7");
    header("Prayers and books");
    add("Prayer Book", "Written for Nood", [&nav] { nav.open(Screen::Prayers); });
    add("Homily 17 on Matthew", "St. John Chrysostom");
    header("Old Testament");
    add("Genesis", "50 chapters");
    add("Exodus", "40 chapters");
    add("Leviticus", "27 chapters");
    add("Numbers", "36 chapters");
    add("Deuteronomy", "34 chapters");

    auto* none = ui::text("No matches.", "muted");
    body->addWidget(none);
    none->hide();
    body->addStretch();

    // Filters titles only. Full-text search needs the real library.
    QObject::connect(search, &QLineEdit::textChanged, screen, [rows, headers, none](const QString& q) {
        bool any = false;
        for (auto* r : rows) {
            const bool match = r->accessibleName().contains(q, Qt::CaseInsensitive);
            r->setVisible(match);
            any = any || match;
        }
        for (auto* h : headers) h->setVisible(q.isEmpty());
        none->setVisible(!any);
    });
    return screen;
}

}  // namespace screens
