#include "screens.hpp"
#include "journey.hpp"
#include <QButtonGroup>

namespace screens {

QWidget* setup(MainWindow& nav) {
    QVBoxLayout* body;
    auto* screen = ui::page(body);
    body->addSpacing(40);
    body->addWidget(ui::text("Prayer and Scripture", "title"));
    body->addWidget(ui::text("Nood can put an Orthodox Christian library on your home screen: the Bible, "
                             "a prayer rope, daily prayers and a reading plan.", "muted"));
    auto* group = new QButtonGroup(screen);
    for (const QString& label : {QString("Add the Orthodox library\nLibrary and Prayer go at the top of your list."),
                                 QString("Skip it\nYou can add them later from Edit list.")}) {
        auto* choice = ui::button(label, "choice");
        choice->setCheckable(true);
        choice->setChecked(group->buttons().isEmpty());
        group->addButton(choice);
        auto mark = [choice, label](bool on) { choice->setText((on ? "●  " : "○  ") + label); };
        mark(choice->isChecked());
        QObject::connect(choice, &QPushButton::toggled, choice, mark);
        body->addWidget(choice);
    }
    body->addStretch();
    body->addWidget(ui::button("Next", "primary", [&nav] {
        journey::start();
        nav.open(Screen::Home);
    }));
    return screen;
}

}  // namespace screens
