#include "emoji_model.h"
#include "history.h"
#include "theme.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

namespace {
bool writeFile(const QString &path, const QByteArray &contents)
{
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size() && file.commit();
}

QByteArray palette(const QByteArray &accent)
{
    return QByteArray(R"({
        "surface":"#141523", "raised":"#292c44", "text":"#fdfdfd", "muted":"#bdbdc1",
        "outline":"#888888", "accent":")") + accent + R"("})";
}
}

class PickerTests : public QObject {
    Q_OBJECT

private slots:
    void rankedSearch();
    void recentsAndFrequency();
    void skinTones();
    void parseTheme();
    void watchTheme();
    void fullDatasetSearch();
};

void PickerTests::rankedSearch()
{
    History history({});
    EmojiModel emoji;
    QVERIFY(emoji.load(R"([
        {"id":"1","name":"face with cat","group":0,"glyph":"A"},
        {"id":"2","name":"cat face","group":0,"glyph":"B"},
        {"id":"3","name":"cat","group":3,"glyph":"C"},
        {"id":"4","name":"kitten","group":3,"glyph":"D","tags":["cat"]},
        {"id":"5","name":"cat toy","group":7,"glyph":"E"}
    ])", [](const QString &) { return true; }));
    EmojiFilter results(emoji, history);
    history.record(u"4"_s);
    history.record(u"1"_s);
    history.record(u"5"_s);

    results.setFilter(u"  CAT  "_s);
    QStringList ids;
    for (int row = 0; row < results.rowCount(); ++row)
        ids.append(results.entry(row)->id);
    QCOMPARE(ids, QStringList({u"3"_s, u"5"_s, u"2"_s, u"1"_s, u"4"_s}));
    results.setFilter(u"zzzz"_s);
    QCOMPARE(results.rowCount(), 0);
    QVERIFY(results.entry(-1) == nullptr);
}

void PickerTests::recentsAndFrequency()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath(u"history.json"_s);
    History usage(path);
    usage.record(u"1F600"_s);
    usage.record(u"1F600"_s);
    usage.record(u"1F44D"_s);
    QVERIFY(usage.setTone(4));
    QVERIFY(usage.save());

    History loaded(path);
    loaded.load();
    QCOMPARE(loaded.tone(), 4);
    QCOMPARE(loaded.rank(u"1F44D"_s), 0);
    QCOMPARE(loaded.rank(u"1F600"_s), 1);
    QCOMPARE(loaded.count(u"1F600"_s), 2);
    EmojiModel model;
    QVERIFY(model.load(R"([
        {"id":"2764","name":"red heart","group":8,"glyph":"❤️"},
        {"id":"1F600","name":"grinning face","group":0,"glyph":"😀"},
        {"id":"1F44D","name":"thumbs up","group":1,"glyph":"👍"}
    ])", [](const QString &) { return true; }));
    EmojiFilter view(model, loaded);
    view.setFilter({});
    QCOMPARE(view.rowCount(), 3);
    QCOMPARE(view.entry(0)->id, u"1F44D"_s);
    for (int i = 0; i < 8; ++i)
        loaded.record(QString::number(i));
    view.refreshHistory();
    QCOMPARE(view.entry(0)->id, u"1F600"_s);
    QCOMPARE(view.entry(1)->id, u"2764"_s);

    QVERIFY(writeFile(path, R"({"version":1,"tone":99,"entries":[
        {"id":"bad","count":55},{"id":"1F600","count":-2},{"id":"1F44D","count":6},
        {"id":"1F44D","count":9},{"id":"1F37F","count":1.2}]})"));
    loaded.load();
    QCOMPARE(loaded.tone(), 0);
    QCOMPARE(loaded.count(u"1F600"_s), 0);
    QCOMPARE(loaded.count(u"1F37F"_s), 0);
    QCOMPARE(loaded.count(u"1F44D"_s), 6);

    QVERIFY(writeFile(path, QByteArray(600 * 1024, ' ')));
    loaded.load();
    QCOMPARE(loaded.count(u"1F44D"_s), 0);
}

void PickerTests::skinTones()
{
    EmojiModel model;
    QVERIFY(model.load(R"([
        {"id":"1F44D","name":"thumbs up","group":1,"glyph":"👍","skins":{"1":"👍🏻","3":"👍🏽"}},
        {"id":"1F1EE-1F1F3","name":"flag: India","group":9,"glyph":"🇮🇳"},
        {"id":"1FAFF","name":"unsupported","group":0,"glyph":"unavailable"}
    ])", [](const QString &text) { return text != u"👍🏻" && text != u"unavailable"; }));
    QCOMPARE(model.rowCount(), 2);
    QCOMPARE(model.entry(0).glyph(0), u"👍"_s);
    QCOMPARE(model.entry(0).glyph(1), u"👍"_s);
    QCOMPARE(model.entry(0).glyph(3), u"👍🏽"_s);
    QCOMPARE(model.entry(0).glyph(-1), u"👍"_s);
    QCOMPARE(model.entry(1).glyph(3), u"🇮🇳"_s);

    History history({});
    EmojiFilter view(model, history);
    view.setFilter(u"thumb"_s);
    model.setTone(3);
    QCOMPARE(view.data(view.index(0, 0), EmojiModel::Glyph).toString(), u"👍🏽"_s);
}

void PickerTests::parseTheme()
{
    const auto defaults = Theme::parse({});
    const auto legacy = Theme::parse(palette("#97B7FF"));
    QCOMPARE(legacy.value(u"accent"_s).value<QColor>(), QColor(u"#97b7ff"_s));
    QCOMPARE(legacy.value(u"secondary"_s), defaults.value(u"secondary"_s));
    QVERIFY(legacy.value(u"secondary"_s) != legacy.value(u"accent"_s));
    QCOMPARE(legacy.value(u"tertiaryContainer"_s), legacy.value(u"raised"_s));
    const auto withContainers = palette("#97B7FF").chopped(1)
                                + R"(,"secondaryContainer":"#334455","tertiary":"#ffccee"})";
    const auto extended = Theme::parse(withContainers);
    QCOMPARE(extended.value(u"secondaryContainer"_s).value<QColor>(), QColor(u"#334455"_s));
    QCOMPARE(extended.value(u"tertiary"_s).value<QColor>(), QColor(u"#ffccee"_s));
    QVERIFY(extended.value(u"onPrimaryContainer"_s).value<QColor>().isValid());
    QCOMPARE(Theme::parse(R"({"accent":"#abcdef"})"), defaults);
    QCOMPARE(Theme::parse(palette("#abcdef00")), defaults);
    QCOMPARE(Theme::parse(palette("rgb(12, 34, 56)")), defaults);
    QCOMPARE(Theme::parse(palette("#abcdef") + " // comment"), defaults);
    QCOMPARE(Theme::parse(palette("#abcdef").chopped(1) + R"(,"raisedHigh":42})"), defaults);
}

void PickerTests::watchTheme()
{
    const QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto configDirectory = directory.filePath(u".config/emoji-picker"_s);
    const auto path = QDir(configDirectory).filePath(u"theme.json"_s);
    Theme theme(path);
    const auto defaults = theme.colors();
    QVERIFY(!QDir(configDirectory).exists());
    QVERIFY(QDir().mkpath(configDirectory));
    QVERIFY(writeFile(path, palette("#445566")));
    QTRY_COMPARE(theme.colors(), Theme::parse(palette("#445566")));
    QVERIFY(writeFile(path, palette("#778899")));
    QTRY_COMPARE(theme.colors(), Theme::parse(palette("#778899")));
    QVERIFY(QFile::remove(path));
    QTRY_COMPARE(theme.colors(), defaults);
    QVERIFY(QDir().rmdir(configDirectory));
    QVERIFY(QDir().mkpath(configDirectory));
    QVERIFY(writeFile(path, palette("#aabbcc")));
    QTRY_COMPARE(theme.colors(), Theme::parse(palette("#aabbcc")));
}

void PickerTests::fullDatasetSearch()
{
    QFile file(u":/data/emoji.json"_s);
    QVERIFY(file.open(QIODevice::ReadOnly));
    EmojiModel model;
    QVERIFY(model.load(file.readAll(), [](const QString &) { return true; }));
    QCOMPARE(model.rowCount(), 1914);
    History history({});
    EmojiFilter view(model, history);
    view.setFilter(u"thumbs up"_s);
    QCOMPARE(view.entry(0)->glyph(3), u"👍🏽"_s);
    view.setFilter(u"flag: India"_s);
    QCOMPARE(view.entry(0)->glyph(0), u"🇮🇳"_s);
    view.setFilter(u"family: man, woman, girl, boy"_s);
    QCOMPARE(view.entry(0)->glyph(0), u"👨‍👩‍👧‍👦"_s);
}

QTEST_GUILESS_MAIN(PickerTests)
#include "picker_tests.moc"
