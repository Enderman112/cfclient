#include <QApplication>
#include "mainwindow.h"
#include "theme.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("cfclient");
    app.setApplicationName("CFClient");

    Theme::apply(app, Theme::Mode::Dark);

    MainWindow w;
    w.show();
    return app.exec();
}
