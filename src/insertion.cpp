#include "insertion.h"

#include <QDebug>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Insertion::Insertion()
{
    m_process.setStandardInputFile(QProcess::nullDevice());
    m_process.setStandardOutputFile(QProcess::nullDevice());
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout, this, [this] {
        if (m_process.state() != QProcess::NotRunning) {
            m_timedOut = true;
            m_process.kill();
        }
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            failed(m_process.errorString(), true);
    }, Qt::QueuedConnection);
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_timeout.stop();
        const auto stderrText = QString::fromLocal8Bit(m_process.readAllStandardError()).trimmed();
        if (m_timedOut) {
            failed(u"timed out"_s, false);
        } else if (status == QProcess::CrashExit) {
            failed(u"crashed"_s, false);
        } else if (code != 0) {
            failed(QStringLiteral("exit code %1 %2").arg(code).arg(stderrText), true);
        } else if (m_step == Step::Copy && m_options.method != Method::Copy) {
            paste();
        } else {
            m_step = Step::Idle;
            emit finished(true);
        }
    });
}

void Insertion::start(const QString &text, InsertionOptions options)
{
    Q_ASSERT(!busy());
    m_text = text;
    m_options = options;
    if (options.method == Method::Type)
        run(Step::Type, u"wtype"_s, {u"--"_s, m_text});
    else
        copy();
}

void Insertion::run(Step step, const QString &program, const QStringList &arguments)
{
    m_step = step;
    m_timedOut = false;
    m_timeout.start(2s);
    m_process.start(program, arguments);
}

void Insertion::copy()
{
    // The wl-copy parent exits after setting the selection. Its child serves the clipboard.
    run(Step::Copy, u"wl-copy"_s, {u"--type"_s, u"text/plain"_s, u"--"_s, m_text});
}

void Insertion::paste()
{
    const auto pasteChord = [this]() -> QStringList {
        switch (m_options.shortcut) {
        case PasteShortcut::CtrlV:
            return {u"-M"_s, u"ctrl"_s, u"-k"_s, u"v"_s, u"-m"_s, u"ctrl"_s};
        case PasteShortcut::CtrlShiftV:
            return {u"-M"_s, u"ctrl"_s, u"-M"_s, u"shift"_s, u"-k"_s, u"v"_s,
                    u"-m"_s, u"shift"_s, u"-m"_s, u"ctrl"_s};
        case PasteShortcut::ShiftInsert:
            return {u"-M"_s, u"shift"_s, u"-k"_s, u"Insert"_s, u"-m"_s, u"shift"_s};
        }
        Q_UNREACHABLE();
    }();
    run(Step::Paste, u"wtype"_s, pasteChord);
}

void Insertion::failed(const QString &error, bool canFallback)
{
    m_timeout.stop();
    qWarning().noquote() << m_process.program() << error;
    if (m_step == Step::Type && canFallback) {
        qInfo("Trying clipboard paste after a typing process failure.");
        copy();
        return;
    }
    if (m_step == Step::Paste)
        qWarning("The emoji is on the clipboard. Paste it manually.");
    m_step = Step::Idle;
    emit finished(false);
}
