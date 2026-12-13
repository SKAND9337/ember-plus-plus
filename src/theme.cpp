#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {
constexpr qint64 maxBytes = 16 * 1024;
const QVariantMap baseColors{
    {u"surface"_s, QColor(u"#171b25"_s)},
    {u"raised"_s, QColor(u"#303749"_s)},
    {u"text"_s, QColor(u"#f1f3ff"_s)},
    {u"muted"_s, QColor(u"#b9c3db"_s)},
    {u"accent"_s, QColor(u"#b3c4ff"_s)},
    {u"outline"_s, QColor(u"#7684a2"_s)},
};

struct PaletteRole {
    QString key;
    QString fallback;
    QColor defaultColor;
};

const PaletteRole extraRoles[]{
    {u"raisedHigh"_s, u"raised"_s, QColor(u"#3d465b"_s)},
    {u"onAccent"_s, u"surface"_s, QColor(u"#202d4d"_s)},
    {u"primaryContainer"_s, u"raised"_s, QColor(u"#374877"_s)},
    {u"onPrimaryContainer"_s, u"text"_s, QColor(u"#dce3ff"_s)},
    {u"secondary"_s, {}, QColor(u"#a7d1c9"_s)},
    {u"secondaryContainer"_s, u"raised"_s, QColor(u"#2c4944"_s)},
    {u"onSecondaryContainer"_s, u"text"_s, QColor(u"#ccede6"_s)},
    {u"tertiary"_s, {}, QColor(u"#efb6c9"_s)},
    {u"tertiaryContainer"_s, u"raised"_s, QColor(u"#604052"_s)},
    {u"onTertiaryContainer"_s, u"text"_s, QColor(u"#ffdae8"_s)},
    {u"hover"_s, u"tertiaryContainer"_s, QColor(u"#604052"_s)},
    {u"onHover"_s, u"onTertiaryContainer"_s, QColor(u"#ffdae8"_s)},
};

const QVariantMap defaults = [] {
    auto colors = baseColors;
    for (const auto &role : extraRoles)
        colors.insert(role.key, role.defaultColor);
    return colors;
}();
}

Theme::Theme(QString path) : m_path(std::move(path)), m_colors(defaults)
{
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(40ms);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Theme::reload);
    reload();
}

QVariantMap Theme::parse(const QByteArray &json)
{
    if (json.size() > maxBytes)
        return defaults;
    const auto doc = QJsonDocument::fromJson(json);
    if (!doc.isObject())
        return defaults;
    const auto object = doc.object();
    static const QRegularExpression hexColor(u"\\A#[0-9a-fA-F]{6}\\z"_s);
    QVariantMap result;
    for (auto it = baseColors.cbegin(); it != baseColors.cend(); ++it) {
        const auto hex = object.value(it.key()).toString();
        if (!hexColor.match(hex).hasMatch())
            return defaults;
        result.insert(it.key(), QColor(hex));
    }
    for (const auto &role : extraRoles) {
        if (!object.contains(role.key)) {
            result.insert(role.key, result.value(role.fallback, role.defaultColor));
            continue;
        }
        const auto hex = object.value(role.key).toString();
        if (!hexColor.match(hex).hasMatch())
            return defaults;
        result.insert(role.key, QColor(hex));
    }
    return result;
}

void Theme::reload()
{
    const QFileInfo info(m_path);
    const QDir directory(info.absolutePath());
    QStringList directories;
    if (directory.exists())
        directories.append(directory.absolutePath());

    QDir ancestor(QFileInfo(directory.absolutePath()).absolutePath());
    while (!ancestor.exists() && ancestor.cdUp()) {}
    if (ancestor.exists() && !directories.contains(ancestor.absolutePath()))
        directories.append(ancestor.absolutePath());

    const auto watched = m_watcher.directories();
    for (const auto &path : watched) {
        if (!directories.contains(path))
            m_watcher.removePath(path);
    }
    for (const auto &path : directories) {
        if (!watched.contains(path))
            m_watcher.addPath(path);
    }

    if (info.isFile() && !m_watcher.files().contains(m_path))
        m_watcher.addPath(m_path);
    QFile file(m_path);
    QVariantMap colors = defaults;
    if (info.isFile() && file.open(QIODevice::ReadOnly))
        colors = parse(file.read(maxBytes + 1));
    if (colors != m_colors) {
        m_colors = std::move(colors);
        emit changed();
    }
}
