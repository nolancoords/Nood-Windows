#include "screens.hpp"
#include <QHBoxLayout>

namespace screens {
namespace {

void verses(QVBoxLayout* body, int first, int last) {
    for (int n = first; n <= last; ++n) {
        auto* line = new QHBoxLayout;
        line->addWidget(ui::text(QString::number(n), "muted"), 0, Qt::AlignTop);
        line->addWidget(ui::text("[add scripture text]", "serif"), 1);
        body->addLayout(line);
    }
}

}  // namespace

QWidget* john3(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, true, &bar);
    topBar(bar, body, nav, "‹", "John 3");
    verses(body, 16, 22);
    body->addStretch();
    return screen;
}

}  // namespace screens
