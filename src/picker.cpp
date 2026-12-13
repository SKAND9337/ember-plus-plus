#include "picker.h"

#include <LayerShellQt/Window>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTextLayout>
#include <QWheelEvent>
#include <QLoggingCategory>

#include <cerrno>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(pickerTiming, PICKER_APP_NAME ".timing", QtWarningMsg)

namespace {
QString configPath()
{
    const auto location = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    return QDir(location).filePath(u"theme.json"_s);
}

QString historyPath()
{
    const auto location = QStandardPaths::writableLocation(QStandardPaths::StateLocation);
    return QDir(location).filePath(u"history.json"_s);
}

bool hasSingleEmojiGlyph(const QString &text, const QFont &font)
{
    QTextLayout layout(text, font);
    layout.beginLayout();
    layout.createLine();
    layout.endLayout();
    const auto runs = layout.glyphRuns(0, -1, QTextLayout::RetrieveGlyphIndexes);
    return runs.size() == 1 && runs.front().rawFont().familyName() == font.family()
        && runs.front().glyphIndexes().size() == 1 && runs.front().glyphIndexes().front() != 0;
}
}

bool PickerView::event(QEvent *event)
{
    if (event->type() != QEvent::Wheel)
        return QQuickView::event(event);

    const auto &wheel = *static_cast<QWheelEvent *>(event);
    // Qt uses angle deltas to seed wheel flick velocity and pixel deltas for touchpad travel.
    constexpr qreal wheelGain = 1.12;
    constexpr qreal touchpadGain = 1.20;
    QWheelEvent adjusted(wheel.position(), wheel.globalPosition(),
                         wheel.pixelDelta() * touchpadGain, wheel.angleDelta() * wheelGain,
                         wheel.buttons(), wheel.modifiers(), wheel.phase(), wheel.inverted(),
                         wheel.source(), wheel.pointingDevice());
    adjusted.setTimestamp(wheel.timestamp());
    const auto handled = QQuickView::event(&adjusted);
    event->setAccepted(adjusted.isAccepted());
    return handled;
}

Picker::Picker(wl_display &display)
    : m_display(display),
      m_history(historyPath()),
      m_filter(m_model, m_history),
      m_theme(configPath())
{
    m_view.setColor(Qt::transparent);
    m_view.setFlags(Qt::FramelessWindowHint);
    m_view.setResizeMode(QQuickView::SizeViewToRootObject);

    auto *layer = LayerShellQt::Window::get(&m_view);
    layer->setScope(QString::fromLatin1(PICKER_APP_NAME));
    layer->setLayer(LayerShellQt::Window::LayerOverlay);
    layer->setAnchors(LayerShellQt::Window::AnchorNone);
    layer->setExclusiveZone(-1);
    layer->setWantsToBeOnActiveScreen(true);
    layer->setActivateOnShow(false);

    connect(&m_theme, &Theme::changed, this, &Picker::colorsChanged);
    connect(&m_insertion, &Insertion::finished, this, [this](bool success) {
        if (success) {
            for (const auto &id : m_pendingIds)
                m_history.record(id);
            saveHistory();
            m_filter.refreshHistory();
        }
        m_pendingIds.clear();
    });

    m_focusTimeout.setSingleShot(true);
    m_focusSettle.setSingleShot(true);
    m_focusSettle.setTimerType(Qt::PreciseTimer);
    connect(&m_focusTimeout, &QTimer::timeout, this, [this] {
        m_sync.reset();
        m_pendingEmoji.clear();
        m_pendingIds.clear();
        qWarning("The compositor did not acknowledge hiding the picker. Insertion cancelled.");
    });
    connect(&m_focusSettle, &QTimer::timeout, this, [this] {
        m_insertion.start(m_pendingEmoji, m_options);
        m_pendingEmoji.clear();
    });
    connect(&m_view, &QQuickWindow::frameSwapped, this, [this] {
        if (m_openTimer.isValid() && m_view.isVisible()) {
            qCInfo(pickerTiming) << "Toggle to first submitted frame:"
                                 << m_openTimer.nsecsElapsed() / 1'000'000.0 << "ms";
            m_openTimer.invalidate();
        }
    }, Qt::QueuedConnection);
}

bool Picker::load()
{
    QFile dataset(u":/data/emoji.json"_s);
    QFont emojiFont(u"Noto Color Emoji"_s);
    emojiFont.setPixelSize(32);
    emojiFont.setStyleStrategy(QFont::NoFontMerging);
    if (!dataset.open(QIODevice::ReadOnly)
        || !m_model.load(dataset.readAll(), [&emojiFont](const QString &glyph) {
            return hasSingleEmojiGlyph(glyph, emojiFont);
        })) {
        qWarning("Could not load emoji data for Noto Color Emoji. Check the noto-fonts-emoji package.");
        return false;
    }
    m_history.load();
    m_model.setTone(m_history.tone());
    m_filter.setFilter({});
    qCInfo(pickerTiming) << "Emoji available in the installed font:" << m_model.rowCount();
    m_view.setInitialProperties({{u"picker"_s, QVariant::fromValue(this)}});
    m_view.loadFromModule(u"EmojiPicker"_s, u"Main"_s);
    return m_view.status() == QQuickView::Ready;
}

void Picker::setTone(int value)
{
    if (m_history.setTone(value)) {
        m_model.setTone(value);
        saveHistory();
        emit toneChanged();
    }
}

void Picker::setGridColumns(int value)
{
    if (m_history.setGridColumns(value)) {
        saveHistory();
        emit gridColumnsChanged();
    }
}

void Picker::filter(const QString &query)
{
    QElapsedTimer timer;
    timer.start();
    m_filter.setFilter(query.left(120));
    const auto hits = m_filter.rowCount();
    qCInfo(pickerTiming) << "Search update:" << timer.nsecsElapsed() / 1'000'000.0
                         << "ms for" << hits << "results";
}

void Picker::addToSelection(int index)
{
    const auto *emoji = m_filter.entry(index);
    if (!emoji || m_selection.size() >= 32)
        return;
    m_selection.append(Pick{emoji->id, emoji->glyph(tone())});
    emit selectionChanged();
}

QStringList Picker::selectionGlyphs() const
{
    QStringList glyphs;
    glyphs.reserve(m_selection.size());
    for (const auto &pick : m_selection)
        glyphs.append(pick.glyph);
    return glyphs;
}

void Picker::clearSelection()
{
    if (m_selection.isEmpty())
        return;
    m_selection.clear();
    emit selectionChanged();
}

void Picker::saveHistory() const
{
    if (!m_history.save())
        qWarning("Could not save emoji history.");
}

bool Picker::toggle(InsertionOptions options)
{
    if (!m_pendingEmoji.isEmpty() || m_insertion.busy())
        return false;

    if (m_view.isVisible()) {
        hide();
        return true;
    }

    m_openTimer.start();
    m_options = options;
    clearSelection();
    auto *layer = LayerShellQt::Window::get(&m_view);
    layer->setDesiredSize(m_view.size());
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
    emit opening();
    m_view.show();
    return true;
}

void Picker::hide()
{
    m_openTimer.invalidate();
    LayerShellQt::Window::get(&m_view)->setKeyboardInteractivity(
        LayerShellQt::Window::KeyboardInteractivityNone);
    m_view.hide();
}

void Picker::choose(int index, bool copyOnly)
{
    if (!m_view.isVisible())
        return;

    if (m_selection.isEmpty()) {
        const auto *emoji = m_filter.entry(index);
        if (!emoji)
            return;
        m_pendingEmoji = emoji->glyph(tone());
        m_pendingIds = {emoji->id};
    } else {
        for (const auto &pick : m_selection) {
            m_pendingEmoji += pick.glyph;
            m_pendingIds.append(pick.id);
        }
        clearSelection();
    }
    if (copyOnly)
        m_options.method = Method::Copy;
    hide();

    // Use the display connection that sent the unmap so the sync is ordered after it.
    static constexpr wl_callback_listener listener{
        .done = [](void *data, wl_callback *, uint32_t) {
            static_cast<Picker *>(data)->unmapAcknowledged();
        },
    };
    m_sync.reset(wl_display_sync(&m_display));
    if (!m_sync || wl_callback_add_listener(m_sync.get(), &listener, this) < 0
        || (wl_display_flush(&m_display) < 0 && errno != EAGAIN)) {
        m_sync.reset();
        m_pendingEmoji.clear();
        m_pendingIds.clear();
        qWarning("Could not synchronize with the compositor. Insertion cancelled.");
        return;
    }
    m_focusTimeout.start(750ms);
}

void Picker::unmapAcknowledged()
{
    m_sync.reset();
    m_focusTimeout.stop();
    // The sync confirms the unmap. Give the compositor a short interval to restore focus.
    m_focusSettle.start(25ms);
}
