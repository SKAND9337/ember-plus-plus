#include "emoji_font.h"

#include <QFont>

#include <hb.h>

#include <algorithm>

namespace {
hb_blob_t *shapingTable(hb_face_t *, hb_tag_t tag, void *data)
{
    static constexpr hb_tag_t tables[]{
        HB_TAG('c', 'm', 'a', 'p'), HB_TAG('G', 'D', 'E', 'F'), HB_TAG('G', 'S', 'U', 'B'),
        HB_TAG('h', 'e', 'a', 'd'), HB_TAG('h', 'h', 'e', 'a'), HB_TAG('h', 'm', 't', 'x'),
        HB_TAG('m', 'a', 'x', 'p'),
    };
    const auto name = QFont::Tag::fromValue(tag);
    if (!name || std::ranges::find(tables, tag) == std::end(tables))
        return hb_blob_get_empty();
    const auto table = static_cast<const QRawFont *>(data)->fontTable(*name);
    return hb_blob_create(table.constData(), unsigned(table.size()), HB_MEMORY_MODE_DUPLICATE,
                          nullptr, nullptr);
}
}

EmojiFont::EmojiFont(const QString &family)
{
    QFont font(family);
    font.setPixelSize(32);
    font.setStyleStrategy(QFont::NoFontMerging);
    m_rawFont = QRawFont::fromFont(font);
    if (!m_rawFont.isValid() || m_rawFont.familyName() != family)
        return;

    auto *face = hb_face_create_for_tables(shapingTable, &m_rawFont, nullptr);
    m_font = hb_font_create(face);
    hb_face_destroy(face);
    m_buffer = hb_buffer_create();
}

EmojiFont::~EmojiFont()
{
    hb_buffer_destroy(m_buffer);
    hb_font_destroy(m_font);
}

bool EmojiFont::hasSingleGlyph(const QString &text) const
{
    if (!m_font)
        return false;
    hb_buffer_reset(m_buffer);
    hb_buffer_set_flags(m_buffer, HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
    hb_buffer_add_utf16(m_buffer, reinterpret_cast<const uint16_t *>(text.utf16()), int(text.size()), 0,
                        int(text.size()));
    hb_buffer_guess_segment_properties(m_buffer);
    hb_shape(m_font, m_buffer, nullptr, 0);
    unsigned count = 0;
    const auto *glyphs = hb_buffer_get_glyph_infos(m_buffer, &count);
    return count == 1 && glyphs->codepoint != 0;
}
