#pragma once

#include "insertion.h"

#include <QLocalServer>
#include <QLockFile>

#include <functional>
#include <optional>

struct Overrides {
    std::optional<Method> method;
    std::optional<PasteShortcut> shortcut;

    InsertionOptions applyTo(InsertionOptions defaults = {}) const;
};

QString endpointPath();
int sendToInstance(const QString &path, Overrides overrides, bool quit);

class InstanceServer : public QObject {
public:
    explicit InstanceServer(const QString &path);
    bool claim();
    bool listen(std::function<bool(Overrides)> toggle);

private:
    void acceptConnections();

    QLockFile m_lock;
    QLocalServer m_server;
    QString m_path;
    std::function<bool(Overrides)> m_toggle;
};
