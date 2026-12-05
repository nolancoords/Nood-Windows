#pragma once
#include <QStackedWidget>
#include <QString>
#include <utility>
#include <vector>

enum class Screen { SignIn, VerifyCode, Setup, Home, CheckIn, Library, Bible, BibleBook, BibleChapter, Prayers, PrayerText, PrayerRope, Widgets, Notes, Mail, MailMessage };

// Owns navigation. Each screen is built fresh when opened.
class MainWindow : public QStackedWidget {
public:
    MainWindow();
    void open(Screen screen, const QString& key = {});
    // Drops the whole back stack and shows `screen` (used after signing in or out).
    void start(Screen screen, const QString& key = {});
    void back();
    // Rebuilds the current screen after the data behind it changed.
    void refresh();
    void showAccessLost(bool lost);
    void maybePromptCompletion();

protected:
    void keyPressEvent(QKeyEvent*) override;

private:
    QWidget* build(Screen screen, const QString& key);
    void render();
    std::vector<std::pair<Screen, QString>> history_{{Screen::Setup, {}}};
    bool accessLost_ = false;
    bool completionPromptShownThisRun_ = false;
};
