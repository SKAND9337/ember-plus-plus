#include "emoji_model.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace Qt::StringLiterals;

const QString &Emoji::glyph(int tone) const
{
    if (tone > 0 && tone <= History::maxTone && !glyphs[tone].isEmpty())
        return glyphs[tone];
    return glyphs.front();
}

int Emoji::score(QStringView query) const
{
    if (query.isEmpty())
        return 1;
    if (foldedName == query || glyphs.front() == query)
        return 4;
    if (foldedName.startsWith(query))
        return 3;
    if (foldedName.contains(query))
        return 2;
    for (const auto &keyword : keywords) {
        if (keyword.contains(query))
            return 1;
    }
    return 0;
}

bool EmojiModel::load(const QByteArray &json, const std::function<bool(const QString &)> &supports)
{
    const auto document = QJsonDocument::fromJson(json);
    if (!document.isArray())
        return false;

    beginResetModel();
    m_entries.clear();
    const auto rows = document.array();
    m_entries.reserve(rows.size());
    for (const auto &row : rows) {
        const auto object = row.toObject();
        Emoji emoji;
        emoji.id = object.value(u"id"_s).toString();
        emoji.name = object.value(u"name"_s).toString();
        emoji.foldedName = emoji.name.toCaseFolded();
        const int group = object.value(u"group"_s).toInt(-1);
        emoji.glyphs[0] = object.value(u"glyph"_s).toString();
        if (emoji.id.isEmpty() || emoji.name.isEmpty() || emoji.glyphs[0].isEmpty()
            || group < 0 || group == 2 || group > 9 || !supports(emoji.glyphs[0]))
            continue;

        const auto tags = object.value(u"tags"_s).toArray();
        for (const auto &tag : tags)
            emoji.keywords.append(tag.toString().toCaseFolded());
        const auto skins = object.value(u"skins"_s).toObject();
        for (int tone = 1; tone <= History::maxTone; ++tone) {
            const auto glyph = skins.value(QString::number(tone)).toString();
            if (!glyph.isEmpty() && supports(glyph))
                emoji.glyphs[tone] = glyph;
        }
        m_entries.append(std::move(emoji));
    }
    endResetModel();
    return !m_entries.isEmpty();
}

void EmojiModel::setTone(int tone)
{
    if (m_tone == tone)
        return;
    m_tone = tone;
    if (!m_entries.isEmpty())
        emit dataChanged(index(0), index(rowCount() - 1), {Glyph});
}

int EmojiModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QVariant EmojiModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return {};
    const auto &emoji = entry(index.row());
    if (role == Glyph)
        return emoji.glyph(m_tone);
    if (role == Name)
        return emoji.name;
    return {};
}

QHash<int, QByteArray> EmojiModel::roleNames() const
{
    return {{Glyph, "glyph"}, {Name, "emojiName"}};
}

EmojiFilter::EmojiFilter(EmojiModel &source, const History &history)
    : m_source(source), m_history(history)
{
    setDynamicSortFilter(false);
    setSourceModel(&m_source);
    sort(0);
}

void EmojiFilter::setFilter(const QString &text)
{
    const auto query = text.simplified().toCaseFolded();
    if (m_query == query && m_matches.size() == m_source.rowCount())
        return;

    m_query = query;
    updateMatches();
}

void EmojiFilter::refreshHistory()
{
    updateMatches();
}

void EmojiFilter::updateMatches()
{
    const int rows = m_source.rowCount();
    m_matches.resize(rows);
    for (int row = 0; row < rows; ++row) {
        const auto &emoji = m_source.entry(row);
        m_matches[row] = {
            emoji.score(m_query),
            m_query.isEmpty() ? m_history.count(emoji.id) : 0,
            m_history.rank(emoji.id),
        };
    }
    invalidate();
}

const Emoji *EmojiFilter::entry(int row) const
{
    const auto source = mapToSource(index(row, 0));
    return source.isValid() ? &m_source.entry(source.row()) : nullptr;
}

bool EmojiFilter::filterAcceptsRow(int row, const QModelIndex &) const
{
    return m_matches.value(row).score > 0;
}

bool EmojiFilter::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
    const int lrow = left.row();
    const int rrow = right.row();
    const auto lmatch = m_matches.value(lrow);
    const auto rmatch = m_matches.value(rrow);
    if (lmatch.score != rmatch.score)
        return lmatch.score > rmatch.score;
    if (m_query.isEmpty()) {
        constexpr int recentLimit = 8;
        if (lmatch.recent < recentLimit || rmatch.recent < recentLimit)
            return lmatch.recent == rmatch.recent ? lrow < rrow : lmatch.recent < rmatch.recent;
        if (lmatch.count < 2 && rmatch.count < 2)
            return lrow < rrow;
        if (lmatch.count != rmatch.count)
            return lmatch.count > rmatch.count;
    }
    return lmatch.recent == rmatch.recent ? lrow < rrow : lmatch.recent < rmatch.recent;
}
