#include "cli/command_line.h"

#include <QApplication>
#include <QCoreApplication>
#include <QPushButton>

int main(int argc, char *argv[]) {
    if (argc > 1) {
        QCoreApplication app(argc, argv);
        QCoreApplication::setApplicationName("dzgen");
        QCoreApplication::setApplicationVersion(DZGEN_VERSION);
        return CommandLine().run(QCoreApplication::arguments());
    }

    QApplication app(argc, argv);
    QPushButton button("Hello world!", nullptr);
    button.resize(200, 100);
    button.show();
    return QApplication::exec();
}