#include "Application.h"
#include <QFileOpenEvent>
#include <QStyle>

namespace mdread {

Application::Application(int &argc, char **argv)
    : QApplication(argc, argv)
{
    setupMetadata();
}

Application::~Application() = default;

Application *Application::instance()
{
    return qobject_cast<Application *>(QCoreApplication::instance());
}

void Application::setupMetadata()
{
    setApplicationName(APP_NAME);
    setApplicationVersion(APP_VERSION);
    setOrganizationName(ORG_NAME);
    setOrganizationDomain(ORG_DOMAIN);

    // Default style
    setStyle("Fusion");
}

bool Application::event(QEvent *e)
{
    // Handle macOS file-open events
    if (e->type() == QEvent::FileOpen) {
        auto *foe = static_cast<QFileOpenEvent *>(e);
        emit applicationStateChanged(Qt::ApplicationActive);
        // The MainWindow will pick up the file via a custom signal
        // For now we just accept it
        e->accept();
        return true;
    }
    return QApplication::event(e);
}

} // namespace mdread
