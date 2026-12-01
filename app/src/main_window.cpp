#include "main_window.hpp"
#include "screens/screens.hpp"
#include <QKeyEvent>

MainWindow::MainWindow() {
    setWindowTitle("Nood");
    render();
}

void MainWindow::open(Screen screen, const QString& key) {
    if (screen == Screen::Home) history_.clear();
    history_.emplace_back(screen, key);
    render();
}

void MainWindow::back() {
    if (history_.size() > 1) history_.pop_back();
    render();
}

void MainWindow::showAccessLost(bool lost) {
    accessLost_ = lost;
    render();
}

// Esc goes back, F11 toggles full screen, F2 previews the "access lost" banner.
void MainWindow::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) back();
    else if (e->key() == Qt::Key_F11) isFullScreen() ? showNormal() : showFullScreen();
    else if (e->key() == Qt::Key_F2) showAccessLost(!accessLost_);
    else QStackedWidget::keyPressEvent(e);
}

QWidget* MainWindow::build(Screen screen, const QString& key) {
    switch (screen) {
        case Screen::Setup:      return screens::setup(*this);
        case Screen::Home:       return screens::home(*this, accessLost_);
        case Screen::Library:    return screens::library(*this);
        case Screen::John3:      return screens::john3(*this);
        case Screen::PrayerText: return screens::prayerText(*this, key);
        case Screen::Prayers:    return screens::prayers(*this);
        case Screen::PrayerRope: return screens::prayerRope(*this);
        case Screen::Widgets:    return screens::widgetsPreview(*this);
        case Screen::Notes:      return screens::notes(*this);
    }
    return new QWidget;
}

void MainWindow::render() {
    QWidget* old = currentWidget();
    QWidget* next = build(history_.back().first, history_.back().second);
    addWidget(next);
    setCurrentWidget(next);
    if (old) {
        removeWidget(old);
        old->deleteLater();  // the click that got us here may still be running
    }
}
