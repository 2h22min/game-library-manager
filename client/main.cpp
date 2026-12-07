#include "gamedetails.h"
#include "mainwindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // These two names decide WHERE QStandardPaths and QSettings keep your files
    QCoreApplication::setOrganizationName("MultiplatformCourse");
    QCoreApplication::setApplicationName("GameLibraryManager");
    QCoreApplication::setApplicationVersion(APP_VERSION); // <- CMakeLists.txt

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "GameLibraryClient_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindow w;
    w.show();
    return QApplication::exec();
}
