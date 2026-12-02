#include "theme.hpp"
#include <QApplication>
#include <QFont>

namespace theme {

void apply(QApplication& app) {
    QFont font;
    font.setFamilies({"Segoe UI", "Inter", "DejaVu Sans"});
    font.setPixelSize(15);
    app.setFont(font);

    app.setStyleSheet(R"(
        QWidget { background: #000; color: #fff; }
        QLabel { background: transparent; }
        QLabel[role="title"]   { font-size: 28px; font-weight: 700; }
        QLabel[role="heading"] { font-family: Georgia, serif; font-size: 18px; font-weight: 700; }
        QLabel[role="serif"]   { font-family: Georgia, serif; font-size: 16px; }
        QLabel[role="muted"]   { color: #8a8a8a; font-size: 13px; }

        QPushButton { background: transparent; border: 1px solid #333; border-radius: 18px; padding: 8px 18px; }
        QPushButton:hover { border-color: #777; }
        QPushButton:focus { border-color: #fff; }
        QPushButton[role="primary"] { background: #fff; color: #000; font-weight: 600; border-radius: 22px; padding: 12px; }
        QPushButton[role="primary"]:disabled { background: #555; color: #222; }
        QPushButton[role="flat"] { border: 1px solid transparent; border-radius: 8px; text-align: left; padding: 8px 4px; font-size: 18px; }
        QPushButton[role="flat"]:hover, QPushButton[role="flat"]:focus { background: #111; }
        QPushButton[role="link"] { border: none; border-radius: 0; background: transparent; color: #8a8a8a; text-decoration: underline; text-align: left; padding: 6px 0; }
        QPushButton[role="link"]:hover, QPushButton[role="link"]:focus { color: #fff; }
        QPushButton[role="link"]:disabled { color: #444; }
        QPushButton[role="choice"] { background: #141414; border: 1px solid #141414; border-radius: 12px; text-align: left; padding: 16px; }
        QPushButton[role="choice"]:checked { border-color: #fff; }
        QPushButton[role="segment"]:checked { background: #fff; color: #000; }

        QLineEdit { background: #141414; border: 1px solid #333; border-radius: 10px; padding: 10px; }
        QLineEdit:focus { border-color: #888; }
        QFrame#card { border: 1px solid #2a2a2a; border-radius: 18px; }
        QScrollArea { border: none; }
        QScrollBar:vertical { background: #000; width: 6px; }
        QScrollBar::handle:vertical { background: #333; border-radius: 3px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
    )");
}

}  // namespace theme
