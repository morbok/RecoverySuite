#include "core/Application.h"
#include <QApplication>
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

    // Create and show the main application window
    recoverysuite::gui::core::Application application;
    int result = application.run();

    recoverysuite::logging::Logger::instance().info("RecoverySuite GUI application exited with code: " + std::to_string(result));
    return result;
}