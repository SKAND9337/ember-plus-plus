#include "instance.h"
#include "picker.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQuickWindow>

#include <algorithm>
#include <span>
#include <string_view>

using namespace Qt::StringLiterals;

namespace {
int run(bool client)
{
    QCoreApplication::setApplicationName(QString::fromLatin1(PICKER_DATA_NAME));
    QCommandLineParser parser;
    parser.setApplicationDescription(u"Wayland emoji picker"_s);
    parser.addHelpOption();
    const QCommandLineOption toggle(u"toggle"_s, u"Toggle the picker, starting it if needed."_s);
    const QCommandLineOption quit(u"quit"_s, u"Stop the resident picker."_s);
    const QCommandLineOption method(u"method"_s, u"Set the insertion method (type, paste, copy). Default: paste."_s,
                                    u"method"_s);
    const QCommandLineOption shortcut(u"paste-shortcut"_s,
                                     u"Set the paste shortcut (ctrl-v, ctrl-shift-v, shift-insert)."_s,
                                     u"shortcut"_s);
    parser.addOptions({toggle, quit, method, shortcut});
    parser.process(*QCoreApplication::instance());
    if (!parser.positionalArguments().isEmpty()
        || (parser.isSet(quit) && (parser.isSet(toggle) || parser.isSet(method) || parser.isSet(shortcut)))) {
        qWarning("Invalid arguments. See --help.");
        return 2;
    }

    Overrides overrides;
    if (parser.isSet(method)) {
        const auto value = parser.value(method);
        if (value == u"type")
            overrides.method = Method::Type;
        else if (value == u"paste")
            overrides.method = Method::Paste;
        else if (value == u"copy")
            overrides.method = Method::Copy;
        else {
            qWarning("--method expects type, paste, or copy.");
            return 2;
        }
    }
    if (parser.isSet(shortcut)) {
        const auto value = parser.value(shortcut);
        if (value == u"ctrl-v")
            overrides.shortcut = PasteShortcut::CtrlV;
        else if (value == u"ctrl-shift-v")
            overrides.shortcut = PasteShortcut::CtrlShiftV;
        else if (value == u"shift-insert")
            overrides.shortcut = PasteShortcut::ShiftInsert;
        else {
            qWarning("--paste-shortcut expects ctrl-v, ctrl-shift-v, or shift-insert.");
            return 2;
        }
    }

    const auto path = endpointPath();
    if (path.isEmpty()) {
        qWarning("User runtime directory is unavailable. Check XDG_RUNTIME_DIR.");
        return 1;
    }
    if (client)
        return sendToInstance(path, overrides, parser.isSet(quit));

    auto *app = qGuiApp;
    auto *wayland = app->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!wayland || !wayland->display()) {
        qWarning("The picker needs a Wayland session.");
        return 1;
    }
    app->setQuitOnLastWindowClosed(false);
    QQuickWindow::setDefaultAlphaBuffer(true);
    // A GPU backend maps every installed OpenGL driver into this resident process, roughly
    // 100 MiB for a small panel that is usually hidden.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND") && qEnvironmentVariableIsEmpty("QSG_RHI_BACKEND")) {
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
        // The platform plugins are loaded by now and the software renderer needs no others. Without this,
        // decoding the logo or checking whether the clipboard can be pasted loads every image plugin,
        // which can bring in Qt Widgets and dozens of codecs. Qt Gui reads PNG without a plugin.
        QCoreApplication::setLibraryPaths({});
    }
    const auto defaults = overrides.applyTo();

    InstanceServer server(path);
    if (!server.claim()) {
        qWarning("Could not acquire the instance lock. A picker may already be running.");
        return 1;
    }
    Picker picker(*wayland->display());
    if (!picker.load())
        return 1;
    if (!server.listen([&picker, defaults](Overrides request) {
            return picker.toggle(request.applyTo(defaults));
        }))
        return 1;
    return app->exec();
}
}

int main(int argc, char *argv[])
{
    const bool client = std::ranges::any_of(std::span(argv + 1, argv + argc), [](std::string_view arg) {
        return arg == "--toggle" || arg == "--quit" || arg == "--help" || arg == "-h" || arg == "--help-all";
    });
    if (client) {
        QCoreApplication app(argc, argv);
        return run(true);
    }

    qputenv("QT_QPA_PLATFORM", "wayland");
    QGuiApplication app(argc, argv);
    return run(false);
}
