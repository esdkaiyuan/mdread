#pragma once

#include <QApplication>

namespace mdread {

/**
 * Application - Custom QApplication subclass
 * Handles global initialization, single instance, and event filtering.
 */
class Application : public QApplication
{
    Q_OBJECT

public:
    explicit Application(int &argc, char **argv);
    ~Application() override;

    static Application *instance();

    /// Organization and app metadata
    static constexpr const char *APP_NAME    = "MDRead";
    static constexpr const char *ORG_NAME    = "MDRead";
    static constexpr const char *ORG_DOMAIN  = "mdread.app";
    static constexpr const char *APP_VERSION = "1.0.0";

signals:
    /// Emitted for macOS Finder / "Open with" file-open events.
    void fileOpenRequested(const QString &path);

protected:
    bool event(QEvent *e) override;

private:
    void setupMetadata();
};

} // namespace mdread
