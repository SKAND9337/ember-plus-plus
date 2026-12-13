#pragma once

#include "emoji_model.h"
#include "insertion.h"
#include "theme.h"

#include <QElapsedTimer>
#include <QQuickView>
#include <QtQml/qqmlregistration.h>

#include <wayland-client.h>

#include <memory>

class PickerView final : public QQuickView {
protected:
    bool event(QEvent *event) override;
};

class Picker : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The resident process owns the picker.")
    Q_PROPERTY(QAbstractItemModel *emojis READ emojis CONSTANT)
    Q_PROPERTY(int tone READ tone WRITE setTone NOTIFY toneChanged)
    Q_PROPERTY(int gridColumns READ gridColumns WRITE setGridColumns NOTIFY gridColumnsChanged)
    Q_PROPERTY(int minGridColumns READ minGridColumns CONSTANT)
    Q_PROPERTY(int maxGridColumns READ maxGridColumns CONSTANT)
    Q_PROPERTY(int selectionCount READ selectionCount NOTIFY selectionChanged)
    Q_PROPERTY(QStringList selectionGlyphs READ selectionGlyphs NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY colorsChanged)

public:
    explicit Picker(wl_display &display);
    bool load();
    bool toggle(InsertionOptions options);
    QAbstractItemModel *emojis() { return &m_filter; }
    int tone() const { return m_history.tone(); }
    void setTone(int value);
    int gridColumns() const { return m_history.gridColumns(); }
    int minGridColumns() const { return History::minGridColumns; }
    int maxGridColumns() const { return History::maxGridColumns; }
    void setGridColumns(int value);
    int selectionCount() const { return int(m_selection.size()); }
    QStringList selectionGlyphs() const;
    QVariantMap colors() const { return m_theme.colors(); }

    Q_INVOKABLE void hide();
    Q_INVOKABLE void filter(const QString &query);
    Q_INVOKABLE void addToSelection(int index);
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE void choose(int index, bool copyOnly);

signals:
    void opening();
    void toneChanged();
    void gridColumnsChanged();
    void selectionChanged();
    void colorsChanged();

private:
    struct Pick {
        QString id;
        QString glyph;
    };

    void unmapAcknowledged();
    void saveHistory() const;

    wl_display &m_display;
    std::unique_ptr<wl_callback, decltype(&wl_callback_destroy)> m_sync{nullptr, wl_callback_destroy};
    QTimer m_focusTimeout;
    QTimer m_focusSettle;
    QString m_pendingEmoji;
    QStringList m_pendingIds;
    QList<Pick> m_selection;
    InsertionOptions m_options;
    Insertion m_insertion;
    History m_history;
    EmojiModel m_model;
    EmojiFilter m_filter;
    Theme m_theme;
    QElapsedTimer m_openTimer;
    PickerView m_view;
};
