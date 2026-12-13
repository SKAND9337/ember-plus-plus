#include "history.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

using namespace Qt::StringLiterals;

namespace {
constexpr qint64 maxBytes = 512 * 1024;
constexpr qsizetype maxEntries = 4096;
constexpr int maxCount = 1'000'000;
}

History::History(QString path) : m_path(std::move(path)) {}

void History::load()
{
    m_recent.clear();
    m_counts.clear();
    m_ranks.clear();
    m_tone = 0;
    m_gridColumns = defaultGridColumns;
    QFile file(m_path);
    if (!QFileInfo(m_path).isFile() || !file.open(QIODevice::ReadOnly))
        return;
    const auto bytes = file.read(maxBytes + 1);
    if (bytes.size() > maxBytes)
        return;
    const auto root = QJsonDocument::fromJson(bytes).object();
    if (root.value(u"version"_s).toInt() != 1)
        return;
    setTone(root.value(u"tone"_s).toInt(-1));
    setGridColumns(root.value(u"gridColumns"_s).toInt(defaultGridColumns));

    const auto entries = root.value(u"entries"_s).toArray();
    if (entries.size() > maxEntries)
        return;
    static const QRegularExpression hexId(u"\\A[0-9A-F]{1,6}(?:-[0-9A-F]{1,6}){0,15}\\z"_s);
    for (const auto &value : entries) {
        const auto entry = value.toObject();
        const auto id = entry.value(u"id"_s).toString();
        const int times = entry.value(u"count"_s).toInt();
        if (id.size() > 111 || !hexId.match(id).hasMatch() || times < 1 || times > maxCount
            || m_counts.contains(id))
            continue;
        m_recent.append(id);
        m_counts.insert(id, times);
    }
    reindex();
}

bool History::save() const
{
    if (!QDir().mkpath(QFileInfo(m_path).absolutePath()))
        return false;
    QJsonArray entries;
    for (const auto &id : m_recent)
        entries.append(QJsonObject{{u"id"_s, id}, {u"count"_s, m_counts.value(id)}});
    const QJsonObject root{
        {u"version"_s, 1},
        {u"tone"_s, m_tone},
        {u"gridColumns"_s, m_gridColumns},
        {u"entries"_s, entries},
    };

    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    const auto bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    return file.write(bytes) == bytes.size() && file.commit();
}

void History::record(const QString &id)
{
    m_recent.removeOne(id);
    m_recent.prepend(id);
    auto &count = m_counts[id];
    if (count < maxCount)
        ++count;
    if (m_recent.size() > maxEntries)
        m_counts.remove(m_recent.takeLast());
    reindex();
}

int History::rank(const QString &id) const
{
    return m_ranks.value(id, int(maxEntries));
}

int History::count(const QString &id) const
{
    return m_counts.value(id);
}

bool History::setTone(int value)
{
    if (value < 0 || value > maxTone || value == m_tone)
        return false;
    m_tone = value;
    return true;
}

bool History::setGridColumns(int value)
{
    if (value < minGridColumns || value > maxGridColumns || value == m_gridColumns)
        return false;
    m_gridColumns = value;
    return true;
}

void History::reindex()
{
    m_ranks.clear();
    for (qsizetype i = 0; i < m_recent.size(); ++i)
        m_ranks.insert(m_recent[i], int(i));
}
