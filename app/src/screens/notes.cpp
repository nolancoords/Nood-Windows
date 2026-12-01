#include "screens.hpp"
#include <QPlainTextEdit>
#include <QSettings>
#include <QTimer>

namespace screens {

QWidget* notes(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, false, &bar);
    topBar(bar, body, nav, "‹", "Notes");

    auto* editor = new QPlainTextEdit;
    editor->setPlaceholderText("Write a note...");
    auto* status = ui::text("Saved on this device", "muted");
    body->addWidget(editor, 1);
    body->addWidget(status);

    auto* settings = new QSettings(screen);
    editor->setPlainText(settings->value("notes/content").toString());

    auto* saveTimer = new QTimer(screen);
    saveTimer->setSingleShot(true);
    saveTimer->setInterval(400);
    QObject::connect(editor, &QPlainTextEdit::textChanged, screen, [editor, settings, status, saveTimer] {
        settings->setValue("notes/content", editor->toPlainText());
        status->setText("Saving...");
        saveTimer->start();
    });
    QObject::connect(saveTimer, &QTimer::timeout, screen, [settings, status] {
        settings->sync();
        status->setText(settings->status() == QSettings::NoError
                            ? "Saved on this device"
                            : "Could not save note.");
    });
    return screen;
}

}  // namespace screens
