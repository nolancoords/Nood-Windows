#pragma once
#include "main_window.hpp"
#include "ui/widgets.hpp"
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace screens {
QWidget* setup(MainWindow& nav);
QWidget* home(MainWindow& nav, bool accessLost);
QWidget* library(MainWindow& nav);
QWidget* john3(MainWindow& nav);
QWidget* prayers(MainWindow& nav);
QWidget* prayerText(MainWindow& nav, const QString& key);
QWidget* prayerRope(MainWindow& nav);
QWidget* widgetsPreview(MainWindow& nav);
QWidget* notes(MainWindow& nav);

// The back or close button at the top left of the window.
inline void topBar(QHBoxLayout* bar, QVBoxLayout* body, MainWindow& nav, const QString& glyph, const QString& title = {}) {
    auto* b = ui::button(glyph, "flat", [&nav] { nav.back(); });
    b->setAccessibleName("Back");
    b->setFixedWidth(40);
    bar->addWidget(b);
    bar->addStretch();
    if (!title.isEmpty()) body->addWidget(ui::text(title, "title"));
}
}  // namespace screens
