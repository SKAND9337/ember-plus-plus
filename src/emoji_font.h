#pragma once

#include <QRawFont>

struct hb_buffer_t;
struct hb_font_t;

// Checks which sequences a font can draw as one glyph. This reads only the shaping tables.
// Laying the text out with Qt would also load the bitmap of every emoji in the font.
class EmojiFont {
public:
    explicit EmojiFont(const QString &family);
    ~EmojiFont();
    Q_DISABLE_COPY_MOVE(EmojiFont)

    bool isValid() const { return m_font != nullptr; }
    bool hasSingleGlyph(const QString &text) const;

private:
    QRawFont m_rawFont;
    hb_font_t *m_font = nullptr;
    hb_buffer_t *m_buffer = nullptr;
};
