#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("cfclient");
    app.setApplicationName("CFClient");

    MainWindow w;
    w.show();
    return app.exec();
}
