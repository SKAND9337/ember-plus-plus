#pragma once

#include <QHash>
#include <QStringList>

class History {
public:
    static constexpr int maxTone = 5;
    static constexpr int minGridColumns = 5;
    static constexpr int maxGridColumns = 10;
    static constexpr int defaultGridColumns = 8;

    explicit History(QString path);
    void load();
    bool save() const;
    void record(const QString &id);

    int rank(const QString &id) const;
    int count(const QString &id) const;
    int tone() const { return m_tone; }
    bool setTone(int value);
    int gridColumns() const { return m_gridColumns; }
    bool setGridColumns(int value);

private:
    void reindex();

    QString m_path;
    QStringList m_recent;
    QHash<QString, int> m_counts;
    QHash<QString, int> m_ranks;
    int m_tone = 0;
    int m_gridColumns = defaultGridColumns;
};
