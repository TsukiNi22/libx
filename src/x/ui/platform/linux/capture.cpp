/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file capture.cpp

File Description:
##  A window kept out of the screen pictures: KWin >= 6.6 and Hyprland, on Wayland
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/process/Command.hpp"
#include "x/ui/overlay/Overlay.hpp"
#include <QGuiApplication>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonArray>
#include <unistd.h>
#include <charconv>
#include <QScreen>
#include <QFile>

static constexpr const char* HIDDEN = "x_capture_hidden"; // property of a window already hidden

static x::app::CommandResult ask(const std::string& program, const std::vector<std::string>& args)
{
    x::app::CommandOptions options;

    options.timeout = std::chrono::seconds(3);
    return x::app::run_command(program, args, options);
}

static x::app::CommandResult kwin(const std::string& path, const std::string& interface, const std::vector<std::string>& call)
{
    std::vector<std::string> args = {"--user", "call", "org.kde.KWin", path, interface};

    args.insert(args.end(), call.begin(), call.end());
    return ask("busctl", args);
}

// Windows can be excluded from the pictures since KWin 6.6
static bool recent_kwin(void)
{
    static const bool recent = [](void) {
        const std::string info = kwin("/KWin", "org.kde.KWin", {"supportInformation"}).output;
        const std::string_view label = "KWin version: ";
        const std::size_t at = info.find(label);
        if (at == std::string::npos) return false;
        const char* end = info.data() + info.size();
        int major = 0;
        int minor = 0;
        const std::from_chars_result first = std::from_chars(info.data() + at + label.size(), end, major);
        if (first.ec != std::errc() || first.ptr == end || *first.ptr != '.') return false;
        if (std::from_chars(first.ptr + 1, end, minor).ec != std::errc()) return false;
        return major > 6 || (major == 6 && minor >= 6);
    }();

    return recent;
}

/*
 * A script of KWin, kept loaded as long as the widget: its windows of this process are excluded, now and when
 * they are shown again. A managed window is known by its title. One that bypasses the window manager (X11) has
 * none there: it is known when it covers its whole screen
*/
static bool hide_with_kwin(QWidget* widget, const QString& title)
{
    static int count = 0;
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);

    if (folder.isEmpty() || !recent_kwin()) return false;
    const std::string name = "x-hide-" + std::to_string(getpid()) + "-" + std::to_string(++count);
    const QString path = folder + "/" + QString::fromStdString(name) + ".js";
    const QString literal = QString::fromUtf8(QJsonDocument(QJsonArray{title}).toJson(QJsonDocument::Compact)).trimmed();
    const QString script = "const title = " + literal + "[0];\n"
        "const same = function (a, b) {\n"
        "    return Math.abs(a.x - b.x) < 2 && Math.abs(a.y - b.y) < 2 && Math.abs(a.width - b.width) < 2 && Math.abs(a.height - b.height) < 2;\n"
        "};\n"
        "const hide = function (w) {\n"
        "    if (w.pid !== " + QString::number(getpid()) + ") return;\n"
        "    if (w.caption.indexOf(title) === 0 || (!w.managed && w.output && same(w.frameGeometry, w.output.geometry)))\n"
        "        w.excludeFromCapture = true;\n"
        "};\n"
        "workspace.windowList().forEach(hide);\n"
        "workspace.windowAdded.connect(hide);\n";

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(script.toUtf8()) < 0) return false;
    file.close();

    const x::app::CommandResult loaded = kwin("/Scripting", "org.kde.kwin.Scripting", {"loadScript", "ss", path.toStdString(), name});
    if (loaded.code != 0 || !loaded.output.starts_with("i ") || loaded.output.starts_with("i -")
        || kwin("/Scripting", "org.kde.kwin.Scripting", {"start"}).code != 0) {
        file.remove();
        return false;
    }
    (void)QObject::connect(widget, &QObject::destroyed, [name, path](void) {
        (void)kwin("/Scripting", "org.kde.kwin.Scripting", {"unloadScript", "s", name});
        QFile::remove(path);
    });
    return true;
}

static bool accepted(const std::vector<std::string>& args)
{
    const x::app::CommandResult result = ask("hyprctl", args);
    return result.code == 0 && QString::fromStdString(result.output).trimmed() == "ok";
}

// A window rule on the title, in the syntax of the running version: Lua (0.55), then the two of the older ones
static bool hide_with_hyprland(const QString& title)
{
    std::string pattern = "^";

    for (const char c: title.toStdString()) {
        if (std::string_view("\\.+*?()|[]{}^$").find(c) != std::string_view::npos) pattern += '\\';
        pattern += (c == ',' || (c >= 0 && c < ' ')) ? '.' : c; // a comma ends the match of a rule
    }
    pattern += '$';

    std::string lua;
    for (const char c: pattern) {
        if (c == '\\' || c == '"') lua += '\\';
        lua += c;
    }

    return accepted({"eval", "hl.window_rule({ match = { title = \"" + lua + "\" }, no_screen_share = true })"})
        || accepted({"keyword", "windowrule", "match:title " + pattern + ", no_screen_share on"})
        || accepted({"keyword", "windowrulev2", "noscreenshare, title:" + pattern});
}

_nodiscard bool x::ui::hide_from_capture(QWidget* widget)
{
    if (widget == nullptr) return false;
    QWidget* window = widget->window();
    const QString platform = QGuiApplication::platformName();

    // Only a Wayland compositor makes pictures without a window: on X11 the screen is read as it is
    if ((platform != "xcb" && !platform.startsWith("wayland")) || qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")) return false;
    const bool hyprland = !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE");
    if (!hyprland && !qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("KDE")) return false;
    if (window->property(HIDDEN).isValid()) return true;

    const Qt::WindowType type = window->windowType();
    const bool unmanaged = window->windowFlags().testFlag(Qt::X11BypassWindowManagerHint) || type == Qt::Popup || type == Qt::ToolTip;
    if (!hyprland && platform == "xcb" && unmanaged) {
        bool covers = false;
        for (const QScreen* screen: QGuiApplication::screens())
            covers = covers || screen->geometry() == window->geometry();
        if (!covers) return false; // KWin could not tell it from the others
    }

    if (window->windowTitle().isEmpty()) {
        static int count = 0;
        window->setWindowTitle(QString("x-hidden-%1-%2").arg(getpid()).arg(++count));
    }
    const bool hidden = hyprland ? hide_with_hyprland(window->windowTitle()) : hide_with_kwin(window, window->windowTitle());
    if (hidden) window->setProperty(HIDDEN, true);
    return hidden;
}
