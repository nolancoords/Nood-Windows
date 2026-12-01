#include "screens.hpp"
#include "book.hpp"
#include <QButtonGroup>
#include <QHBoxLayout>
#include <memory>

namespace screens {

QWidget* prayerRope(MainWindow& nav) {
    QVBoxLayout* body;
    QHBoxLayout* bar;
    auto* screen = ui::page(body, false, &bar);
    topBar(bar, body, nav, "✕");

    struct Rope { int count = 0; int knots = 100; };
    auto rope = std::make_shared<Rope>();
    auto* ring = new ui::Ring(220);
    ring->setFocusPolicy(Qt::StrongFocus);
    ring->setCursor(Qt::PointingHandCursor);
    auto draw = [ring, rope] {
        ring->set(QString::number(rope->count), QString("of %1").arg(rope->knots),
                  double(rope->count) / rope->knots);
    };
    ring->onClick = [rope, draw] {
        if (rope->count < rope->knots) ++rope->count;
        draw();
    };
    draw();

    body->addStretch();
    body->addWidget(ring, 0, Qt::AlignHCenter);
    const auto* jesus = book::prayers().find("jesus-prayer");
    auto* words = ui::text(jesus && !jesus->blocks.empty() ? jesus->blocks.front().text : QString(), "serif");
    words->setAlignment(Qt::AlignCenter);
    body->addWidget(words);
    body->addStretch();
    auto* hint = ui::text("Click the circle to pray. One click, one knot.", "muted");
    hint->setAlignment(Qt::AlignCenter);
    body->addWidget(hint);

    auto* sizes = new QHBoxLayout;
    auto* group = new QButtonGroup(screen);
    sizes->addStretch();
    for (int knots : {33, 50, 100}) {
        auto* b = ui::button(QString::number(knots), "segment", [rope, draw, knots] {
            *rope = {0, knots};
            draw();
        });
        b->setCheckable(true);
        b->setChecked(knots == 100);
        group->addButton(b);
        sizes->addWidget(b);
    }
    sizes->addStretch();
    body->addLayout(sizes);

    auto* actions = new QHBoxLayout;
    actions->addWidget(ui::button("Start over", "pill", [rope, draw] { rope->count = 0; draw(); }));
    actions->addWidget(ui::button("Daily prayers", "pill", [&nav] { nav.open(Screen::Prayers); }));
    body->addLayout(actions);
    return screen;
}

}  // namespace screens
