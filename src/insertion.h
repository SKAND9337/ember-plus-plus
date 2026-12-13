#pragma once

#include <QProcess>
#include <QTimer>

enum class Method : char { Type = 't', Paste = 'p', Copy = 'c' };
enum class PasteShortcut : char { CtrlV = 'v', CtrlShiftV = 's', ShiftInsert = 'i' };

struct InsertionOptions {
    Method method = Method::Paste;
    PasteShortcut shortcut = PasteShortcut::CtrlV;
};

class Insertion : public QObject {
    Q_OBJECT

public:
    Insertion();

    void start(const QString &text, InsertionOptions options);
    bool busy() const { return m_step != Step::Idle; }

signals:
    void finished(bool success);

private:
    enum class Step { Idle, Type, Copy, Paste };

    void run(Step step, const QString &program, const QStringList &arguments);
    void copy();
    void paste();
    void failed(const QString &error, bool canFallback);

    QProcess m_process;
    QTimer m_timeout;
    Step m_step = Step::Idle;
    bool m_timedOut = false;
    QString m_text;
    InsertionOptions m_options;
};
