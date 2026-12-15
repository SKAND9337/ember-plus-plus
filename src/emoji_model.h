#pragma once

#include "history.h"

#include <QAbstractListModel>
#include <QSortFilterProxyModel>

#include <array>
#include <functional>

struct Emoji {
    QString id;
    QString name;
    QString foldedName;
    QString keywords; // Case folded, one per line.
    std::array<QString, History::maxTone + 1> glyphs;

    const QString &glyph(int tone) const;
    int score(QStringView query) const;
};

class EmojiModel : public QAbstractListModel {
public:
    enum { Glyph = Qt::UserRole + 1, Name };

    bool load(const QByteArray &json, const std::function<bool(const QString &)> &supports);
    void setTone(int tone);
    const Emoji &entry(int row) const { return m_entries.at(row); }
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    QList<Emoji> m_entries;
    int m_tone = 0;
};

class EmojiFilter : public QSortFilterProxyModel {
public:
    EmojiFilter(EmojiModel &source, const History &history);
    void setFilter(const QString &text);
    void refreshHistory();
    const Emoji *entry(int row) const;

private:
    struct Match {
        int score = 1;
        int count = 0;
        int recent = 0;
    };

    void updateMatches();
    bool filterAcceptsRow(int row, const QModelIndex &) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

    EmojiModel &m_source;
    const History &m_history;
    QString m_query;
    QList<Match> m_matches;
};
