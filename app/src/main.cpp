#include "auth.hpp"
#include "main_window.hpp"
#include "ui/theme.hpp"
#include <QApplication>
#include <QCoreApplication>
#include <QIcon>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Nood");
    QCoreApplication::setApplicationName("Nood");
    theme::apply(app);
    app.setWindowIcon(QIcon(":/logo.png"));
    MainWindow window;
    window.setWindowIcon(QIcon(":/logo.png"));
    window.resize(520, 860);
    window.showFullScreen();

    // If the server has revoked this session, go back to sign-in. Offline is fine.
    if (auth::signedIn()) {
        auth::validate(&window, [&window](bool stillValid) {
            if (stillValid) return;
            auth::signOut();
            window.start(Screen::SignIn);
        });
    }
    return app.exec();
}
