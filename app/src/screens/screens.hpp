#pragma once
#include "main_window.hpp"
#include "ui/widgets.hpp"
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

namespace screens {
QWidget* signIn(MainWindow& nav);
QWidget* verifyCode(MainWindow& nav, const QString& email);
QWidget* setup(MainWindow& nav);
QWidget* home(MainWindow& nav, bool accessLost);
QWidget* checkIn(MainWindow& nav);
QWidget* checkIn(MainWindow& nav);
QWidget* library(MainWindow& nav);
QWidget* bible(MainWindow& nav);
QWidget* bibleBook(MainWindow& nav, const QString& id);
QWidget* bibleChapter(MainWindow& nav, const QString& reference);
QWidget* prayers(MainWindow& nav);
QWidget* prayerText(MainWindow& nav, const QString& key);
QWidget* prayerRope(MainWindow& nav);
QWidget* widgetsPreview(MainWindow& nav);
QWidget* notes(MainWindow& nav);
QWidget* mailInbox(MainWindow& nav);
QWidget* mailMessage(MainWindow& nav, const QString& key);
// Drops the inbox held in memory (on disconnect and sign-out).
void clearMailCache();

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
