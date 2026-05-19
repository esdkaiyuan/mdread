/**
 * MDRead - Markdown Editor
 * main.cpp - Application entry point
 */

#include "app/Application.h"
#include "app/MainWindow.h"
#include "core/i18n/TranslationManager.h"
#include "core/theme/ThemeManager.h"
#include "utils/Logger.h"

#include <QSurfaceFormat>
#include <QIcon>

int main(int argc, char *argv[])
{
    // High DPI support
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    // OpenGL format for WebEngine
    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);

    mdread::Application app(argc, argv);

    // Initialize logging
    mdread::Logger::instance().init();
    mdread::Logger::instance().info("MDRead starting...");

    // Initialize translation system
    auto &i18n = mdread::TranslationManager::instance();
    i18n.initialize(&app);

    // Initialize theme system
    auto &theme = mdread::ThemeManager::instance();
    theme.initialize(&app);

    // Set app icon
    app.setWindowIcon(QIcon(":/icons/mdread.svg"));

    // Create and show main window
    mdread::MainWindow mainWindow;
    mainWindow.show();

    // Open files from command line
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (!args[i].startsWith('-')) {
            mainWindow.openFile(args[i]);
        }
    }

    mdread::Logger::instance().info("MDRead ready.");
    return app.exec();
}
