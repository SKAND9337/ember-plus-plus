#pragma once

#include <QFileSystemWatcher>
#include <QTimer>
#include <QVariantMap>

class Theme : public QObject {
    Q_OBJECT

public:
    explicit Theme(QString path);
    const QVariantMap &colors() const { return m_colors; }
    static QVariantMap parse(const QByteArray &json);

signals:
    void changed();

private:
    void reload();

    QString m_path;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QVariantMap m_colors;
};
