#include "cli/command_line.h"
#include "cli/kd/texts.h"
#include "gui/app_settings.h"
#include "gui/main_window.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QTranslator>

int main(int argc, char *argv[]) {
    if (argc > 1) {
        QCoreApplication app(argc, argv);
        QCoreApplication::setApplicationName("dzgen");
        QCoreApplication::setApplicationVersion(DZGEN_VERSION);
        return CommandLine().run(QCoreApplication::arguments());
    }

    QApplication app(argc, argv);
    QApplication::setApplicationName("dzgen");
    QApplication::setApplicationVersion(DZGEN_VERSION);

    const QString language = AppSettings().language();
    const bool german = language == u"system" ? kd::cli::Texts::get().german : language == u"de";
    QTranslator translator;
    if (translator.load(german ? "dzgen_de" : "dzgen_en", ":/i18n")) {
        QApplication::installTranslator(&translator);
    }

    QFile style(":/styles/kd-ui.qss");
    if (style.open(QIODevice::ReadOnly)) {
        app.setStyleSheet(QString::fromUtf8(style.readAll()));
    }

    MainWindow window;
    window.show();
    return QApplication::exec();
}