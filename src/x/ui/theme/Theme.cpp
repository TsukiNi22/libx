/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Theme.cpp

File Description:
##  The theme of the application: Fusion style, palette, style sheet and the scheme of the desktop
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/Theme.hpp"
#include <QGuiApplication>
#include <QFontDatabase>
#include <QStyleFactory>
#include <QLibraryInfo>
#include <QStyleHints>
#include <QTranslator>
#include <functional>
#include <optional>
#include <QPointer>
#include <QPalette>
#include <vector>
#include <QFont>

namespace {

struct Listener {
    QPointer<QObject> context;
    std::function<void(void)> changed;
};

struct State {
    QApplication* app = nullptr; // nullptr: apply() not called
    x::design::Mode mode = x::design::Mode::Auto;
    x::design::Scheme scheme = x::design::Scheme::Dark;
    QString extra; // style sheet of the application
    std::vector<Listener> listeners;
    std::optional<x::design::Language> language; // nullopt: the one of the system
    QPointer<QTranslator> words; // Qt's own ones, child of the application
};

State& state(void)
{
    static State current;
    return current;
}

QPalette palette_of(const x::design::Scheme scheme)
{
    const std::function<QColor(const x::design::Color)> of = [scheme](const x::design::Color name) {return x::ui::color(scheme, name);};
    QPalette palette;

    palette.setColor(QPalette::Window, of(x::design::Color::Bg));
    palette.setColor(QPalette::WindowText, of(x::design::Color::Text));
    palette.setColor(QPalette::Base, of(x::design::Color::CodeBg));
    palette.setColor(QPalette::AlternateBase, of(x::design::Color::Surface));
    palette.setColor(QPalette::Text, of(x::design::Color::Text));
    palette.setColor(QPalette::Button, of(x::design::Color::CodeBg));
    palette.setColor(QPalette::ButtonText, of(x::design::Color::Text));
    palette.setColor(QPalette::Highlight, of(x::design::Color::Accent));
    palette.setColor(QPalette::HighlightedText, of(x::design::Color::AccentText));
    palette.setColor(QPalette::ToolTipBase, of(x::design::Color::Surface));
    palette.setColor(QPalette::ToolTipText, of(x::design::Color::Text));
    palette.setColor(QPalette::PlaceholderText, of(x::design::Color::Muted));
    palette.setColor(QPalette::Link, of(x::design::Color::Accent));
    palette.setColor(QPalette::Disabled, QPalette::Text, of(x::design::Color::Muted));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, of(x::design::Color::Muted));
    palette.setColor(QPalette::Disabled, QPalette::WindowText, of(x::design::Color::Muted));
    return palette;
}

// The scheme of the mode, applied to the application and told to the listeners
void refresh(void)
{
    State& current = state();
    const bool dark = QGuiApplication::styleHints()->colorScheme() != Qt::ColorScheme::Light;

    current.scheme = x::design::resolve_scheme(current.mode, dark);
    current.app->setPalette(palette_of(current.scheme));
    current.app->setStyleSheet(x::ui::style_sheet(current.scheme) + x::ui::expand_style(current.extra, current.scheme));

    std::erase_if(current.listeners, [](const Listener& listener) {return listener.context.isNull();});
    // A listener may add one: a copy is walked
    const std::vector<Listener> listeners = current.listeners;
    for (const Listener& listener: listeners)
        if (!listener.context.isNull()) listener.changed();
}

// Qt's own words (OK / Cancel, menu of a line edit) in the language, when Qt's translations are there
void translate_qt(void)
{
    State& current = state();
    const x::design::Language language = current.language.value_or(x::design::system_language());

    delete current.words.data(); // removes itself from the application
    if (language == x::design::Language::En) return;

    const std::string_view code = x::design::language_code(language);
    const QString name = "qtbase_" + QString::fromUtf8(code.data(), static_cast<qsizetype>(code.size()));
    QTranslator* words = new QTranslator(current.app);

    // Beside the program first (Windows bundle), then the one of Qt
    if (words->load(name, current.app->applicationDirPath() + "/translations") || words->load(name, QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        current.app->installTranslator(words);
        current.words = words;
    } else {
        delete words;
    }
}

} // namespace

void x::ui::Theme::apply(QApplication& app, const x::design::Mode mode, const QString& extra)
{
    State& current = state();
    const bool first = current.app != &app;

    current.app = &app;
    current.mode = mode;
    current.extra = extra;
    if (first) {
        // Fusion: the same metrics on every system, fully drawn from the palette and the style sheet
        app.setStyle(QStyleFactory::create("Fusion"));
        QFont font = app.font();
        if (font.pointSizeF() < 10.0) font.setPointSizeF(10.0);
        app.setFont(font);
        (void)QObject::connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, &app, [](Qt::ColorScheme) {
            if (state().mode == x::design::Mode::Auto) refresh();
        });
        (void)QObject::connect(&app, &QObject::destroyed, [](QObject*) {state().app = nullptr;});
        translate_qt();
    }
    refresh();
}

void x::ui::Theme::setMode(const x::design::Mode mode)
{
    state().mode = mode;
    if (state().app != nullptr) refresh();
}

void x::ui::Theme::setLanguage(const x::design::Language language)
{
    state().language = language;
    if (state().app != nullptr) translate_qt();
}

void x::ui::Theme::onChange(QObject* context, std::function<void(void)> changed)
{
    state().listeners.push_back({context, std::move(changed)});
}

x::design::Mode x::ui::Theme::mode(void) // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return state().mode;
}

x::design::Scheme x::ui::Theme::scheme(void) // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return state().scheme;
}

QColor x::ui::Theme::color(const x::design::Color name) // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return x::ui::color(state().scheme, name);
}

QColor x::ui::color(const x::design::Scheme scheme, const x::design::Color name)
{
    const x::design::Rgb value = x::design::color(scheme, name);

    return QColor(value.r, value.g, value.b);
}

QString x::ui::monospace_family(void)
{
    const QStringList installed = QFontDatabase::families();

    for (const std::string_view family: x::design::metric::mono_families) {
        const QString name = QString::fromUtf8(family.data(), static_cast<qsizetype>(family.size()));
        if (installed.contains(name, Qt::CaseInsensitive)) return name;
    }
    return QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
}
