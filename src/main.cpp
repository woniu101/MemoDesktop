#include "AppController.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setQuitOnLastWindowClosed(false);
    app.setApplicationName(QStringLiteral("MemoDesktop"));
    app.setOrganizationName(QStringLiteral("MemoDesktop"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));

    AppController controller;
    controller.initialize();

    return app.exec();
}
