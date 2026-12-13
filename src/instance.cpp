#include "instance.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDeadlineTimer>
#include <QDir>
#include <QLocalSocket>
#include <QStandardPaths>
#include <QThread>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {
constexpr qsizetype requestSize = 4;
constexpr auto instanceTimeout = 4s;

enum class Reply { Accepted, Missing, Rejected, Disconnected, Failed };

qint64 lockOwner(const QLockFile &lock)
{
    qint64 pid = 0;
    return lock.getLockInfo(&pid, nullptr, nullptr) ? pid : 0;
}

bool waitForExit(const QLockFile &lock, qint64 originalOwner = 0)
{
    QDeadlineTimer deadline(instanceTimeout);
    while (const auto pid = lockOwner(lock)) {
        if (originalOwner && pid != originalOwner)
            break;
        if (deadline.hasExpired())
            return false;
        QThread::msleep(25);
    }
    return true;
}

Reply sendRequest(const QString &path, const QByteArray &message)
{
    QLocalSocket socket;
    socket.connectToServer(path);
    if (!socket.waitForConnected(250)) {
        if (socket.error() == QLocalSocket::ServerNotFoundError
            || socket.error() == QLocalSocket::ConnectionRefusedError)
            return Reply::Missing;
        qWarning().noquote() << "Cannot connect to the picker:" << socket.errorString();
        return Reply::Failed;
    }

    if (socket.write(message) != message.size()
        || (socket.bytesToWrite() && !socket.waitForBytesWritten(1000))
        || (!socket.bytesAvailable() && !socket.waitForReadyRead(1000))) {
        if (socket.state() == QLocalSocket::UnconnectedState)
            return Reply::Disconnected;
        qWarning("The running picker did not acknowledge the request.");
        return Reply::Failed;
    }
    return socket.read(1) == "1" ? Reply::Accepted : Reply::Rejected;
}

std::optional<Overrides> parseToggle(const QByteArray &request)
{
    if (request.size() != requestSize || request.front() != 'T' || request.back() != '\n')
        return std::nullopt;
    const auto method = request[1];
    const auto shortcut = request[2];
    if (method != '-' && method != char(Method::Type) && method != char(Method::Paste)
        && method != char(Method::Copy))
        return std::nullopt;
    if (shortcut != '-' && shortcut != char(PasteShortcut::CtrlV)
        && shortcut != char(PasteShortcut::CtrlShiftV) && shortcut != char(PasteShortcut::ShiftInsert))
        return std::nullopt;

    Overrides overrides;
    if (method != '-')
        overrides.method = Method(method);
    if (shortcut != '-')
        overrides.shortcut = PasteShortcut(shortcut);
    return overrides;
}
}

InsertionOptions Overrides::applyTo(InsertionOptions defaults) const
{
    return {method.value_or(defaults.method), shortcut.value_or(defaults.shortcut)};
}

QString endpointPath()
{
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty())
        return {};

    const QString display = qEnvironmentVariable("WAYLAND_DISPLAY", u"wayland-0"_s);
    const QString displayPath = QDir::cleanPath(QDir(runtime).absoluteFilePath(display));
    const auto identifier = QCryptographicHash::hash(displayPath.toUtf8(), QCryptographicHash::Sha256)
                                .toHex().left(16);
    return QDir(runtime).filePath(QCoreApplication::applicationName()
                                 + u'-' + QString::fromLatin1(identifier));
}

int sendToInstance(const QString &path, Overrides overrides, bool quit)
{
    QByteArray request = quit ? "Q--\n" : "T--\n";
    if (overrides.method)
        request[1] = char(*overrides.method);
    if (overrides.shortcut)
        request[2] = char(*overrides.shortcut);

    const QLockFile lock(path + u".lock"_s);
    const auto quittingPid = quit ? lockOwner(lock) : 0;
    Reply reply = sendRequest(path, request);
    if (reply == Reply::Accepted && quittingPid && !waitForExit(lock, quittingPid)) {
        qWarning("The picker acknowledged quit but is still shutting down.");
        return 1;
    }

    // An older resident can acknowledge quit while its socket still accepts connections.
    if (reply == Reply::Disconnected && !quit && waitForExit(lock))
        reply = Reply::Missing;

    if (reply == Reply::Missing && !quit) {
        if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), {})) {
            qWarning("Could not start the picker.");
            return 1;
        }
        QDeadlineTimer deadline(instanceTimeout);
        do {
            QThread::msleep(25);
            reply = sendRequest(path, request);
        } while (reply == Reply::Missing && !deadline.hasExpired());
    }
    if (reply == Reply::Missing)
        qWarning("No picker is listening on this Wayland display.");
    if (reply == Reply::Rejected)
        qWarning("Picker is busy. Try again after insertion finishes.");
    if (reply == Reply::Disconnected)
        qWarning("The running picker disconnected before acknowledging the request.");
    return reply == Reply::Accepted ? 0 : 1;
}

InstanceServer::InstanceServer(const QString &path)
    : m_lock(path + u".lock"_s), m_path(path)
{
    m_lock.setStaleLockTime(0);
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, &InstanceServer::acceptConnections);
}

bool InstanceServer::claim()
{
    return m_lock.tryLock(0);
}

bool InstanceServer::listen(std::function<bool(Overrides)> toggle)
{
    Q_ASSERT(m_lock.isLocked());
    m_toggle = std::move(toggle);
    QLocalServer::removeServer(m_path);
    if (m_server.listen(m_path))
        return true;

    qWarning().noquote() << "Cannot listen for toggles:" << m_server.errorString();
    return false;
}

void InstanceServer::acceptConnections()
{
    while (auto *socket = m_server.nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        // Limit partial requests and the number of clients that can hold one open.
        if (m_server.findChildren<QLocalSocket *>(Qt::FindDirectChildrenOnly).size() > 16) {
            socket->abort();
            continue;
        }
        socket->setReadBufferSize(requestSize + 1);
        QTimer::singleShot(1s, socket, &QLocalSocket::abort);
        const auto read = [this, socket] {
            if (socket->bytesAvailable() < requestSize)
                return;

            const auto request = socket->read(requestSize + 1);
            const bool quit = request == "Q--\n";
            const auto overrides = parseToggle(request);
            const bool accepted = quit || (overrides && m_toggle(*overrides));
            socket->write(accepted ? "1" : "0", 1);
            socket->flush();
            socket->disconnectFromServer();
            if (quit)
                QCoreApplication::quit();
        };
        connect(socket, &QLocalSocket::readyRead, this, read);
        read();
    }
}
