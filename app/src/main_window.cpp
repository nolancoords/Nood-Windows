#include "main_window.hpp"
#include "journey.hpp"
#include "auth.hpp"
#include "screens/screens.hpp"
#include <QCoreApplication>
#include <QKeyEvent>
#include <QMessageBox>
#include <QTimer>

MainWindow::MainWindow() {
    setWindowTitle("Nood");
    // Sign-in gate: no saved session means the app opens on the sign-in screen.
    if (!auth::signedIn()) history_ = {{Screen::SignIn, {}}};
    render();
    QTimer::singleShot(0, this, [this] { maybePromptCompletion(); });
}

void MainWindow::open(Screen screen, const QString& key) {
    if (screen == Screen::Home) history_.clear();
    history_.emplace_back(screen, key);
    render();
}

void MainWindow::start(Screen screen, const QString& key) {
    history_.clear();
    history_.emplace_back(screen, key);
    render();
}

void MainWindow::back() {
    if (history_.size() <= 1) return;  // nothing to go back to; keeps typed text on the root screen
    history_.pop_back();
    render();
}

void MainWindow::refresh() { render(); }

void MainWindow::showAccessLost(bool lost) {
    accessLost_ = lost;
    render();
}

void MainWindow::maybePromptCompletion() {
    if (completionPromptShownThisRun_ || journey::active()) return;
    completionPromptShownThisRun_ = true;

    QMessageBox prompt(QMessageBox::Information, "90-day journey complete",
                       "You completed your 90-day journey.",
                       QMessageBox::NoButton, this);
    auto* end = prompt.addButton("End session", QMessageBox::RejectRole);
    auto* continueJourney = prompt.addButton("Continue", QMessageBox::AcceptRole);
    prompt.setDefaultButton(continueJourney);
    prompt.exec();

    if (prompt.clickedButton() == end) {
        QCoreApplication::quit();
    } else if (prompt.clickedButton() == continueJourney) {
        if (!journey::startNextJourney()) {
            QMessageBox::critical(this, "Could not save", "A new journey could not be started.");
            return;
        }
        completionPromptShownThisRun_ = false;
        if (history_.back().first == Screen::Home) start(Screen::Home);
    }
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
        case Screen::SignIn:     return screens::signIn(*this);
        case Screen::VerifyCode: return screens::verifyCode(*this, key);
        case Screen::Setup:      return screens::setup(*this);
        case Screen::Home:       return screens::home(*this, accessLost_);
        case Screen::CheckIn:    return screens::checkIn(*this);
        case Screen::Library:    return screens::library(*this);
        case Screen::Bible:      return screens::bible(*this);
        case Screen::BibleBook:  return screens::bibleBook(*this, key);
        case Screen::BibleChapter: return screens::bibleChapter(*this, key);
        case Screen::PrayerText: return screens::prayerText(*this, key);
        case Screen::Prayers:    return screens::prayers(*this);
        case Screen::PrayerRope: return screens::prayerRope(*this);
        case Screen::Widgets:    return screens::widgetsPreview(*this);
        case Screen::Notes:      return screens::notes(*this);
        case Screen::Mail:       return screens::mailInbox(*this);
        case Screen::MailMessage: return screens::mailMessage(*this, key);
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
