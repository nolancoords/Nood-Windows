#include "main_window.hpp"
#include "ui/theme.hpp"
#include <QApplication>
#include <QIcon>
#include <QCoreApplication>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Nood");
    QCoreApplication::setApplicationName("Nood");
    theme::apply(app);
    app.setWindowIcon(QIcon(":/logo.png"));
    MainWindow window;
    window.setWindowIcon(QIcon(":/logo.png"));
    window.resize(520, 860);
    window.show();
    return app.exec();
}
