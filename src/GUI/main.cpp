#include "core/Application.h"
#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include <QSettings>
#include <QLibraryInfo>
#include <QIcon>
#include <QLoggingCategory>
#include "Logging/Logger.h"

int main(int argc, char *argv[])
{
    // Initialize logging
    recoverysuite::logging::Logger::instance().info("Starting RecoverySuite GUI application");

    QApplication app(argc, argv);

    // Set application metadata
    QApplication::setApplicationName("RecoverySuite");
    QApplication::setApplicationDisplayName("RecoverySuite");
    QApplication::setApplicationVersion("1.0.0-prototype");
    QApplication::setOrganizationName("RecoverySuite Team");


    // Set application icon (if available)
    // QIcon appIcon(":/icons/recoverysuite.png");
    // app.setWindowIcon(appIcon);

    // Interface language: View -> Language stores "ui/language" ("system", "en" or a
    // locale name such as "tr_TR"); "system" follows the desktop's preferred languages.
    QTranslator translator, qtTranslator;
    const QString chosen = QSettings().value("ui/language", "system").toString();
    QStringList uiLanguages = chosen == "system" ? QLocale::system().uiLanguages() : QStringList{chosen};
    for (const QString &locale : uiLanguages) {
        if (QLocale(locale).language() == QLocale::English) break;
        const QString baseName = "RecoverySuite_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            app.installTranslator(&translator);
            QLocale::setDefault(QLocale(locale));
            if (qtTranslator.load(QLocale(locale), "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
                app.installTranslator(&qtTranslator);
            break;
        }
    }

    // Create and show the main application window
    recoverysuite::gui::core::Application application;
    int result = application.run();

    recoverysuite::logging::Logger::instance().info("RecoverySuite GUI application exited with code: " + std::to_string(result));
    return result;
}