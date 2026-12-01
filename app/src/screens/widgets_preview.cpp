#include "screens.hpp"
#include "journey.hpp"
#include <QDateTime>
#include <QHBoxLayout>

namespace screens {
namespace {

QFrame* card(bool wide) {
    auto* frame = new QFrame;
    frame->setObjectName("card");
    auto* layout = new QBoxLayout(wide ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom, frame);
    layout->setContentsMargins(18, 14, 18, 14);

    auto* ring = new ui::Ring(120);
    ring->set(QDateTime::currentDateTime().toString("h:mm AP").section(' ', 0, 0), journey::label(), journey::progress());
    layout->addWidget(ring, 0, Qt::AlignCenter);

    auto* list = new QVBoxLayout;
    for (const char* name : {"Library", "Prayer", "Calendar", "Maps"}) list->addWidget(ui::text(name));
    layout->addLayout(list);
    return frame;
}

}  // namespace

QWidget* widgetsPreview(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, false, &bar);
    topBar(bar, body, nav, "<", "Widgets");
    body->addWidget(card(true));
    body->addWidget(card(false));
    body->addStretch();
    return screen;
}

}  // namespace screens
