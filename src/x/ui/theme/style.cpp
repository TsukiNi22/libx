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
##  @file style.cpp

File Description:
##  The "@token" of the style sheets replaced by the values of the design
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/sheets.hpp"
#include "x/ui/theme/Theme.hpp"
#include <utility>
#include <array>

// Value of a token without its '@', empty: unknown
static QString value_of(const QString& token, const x::design::Scheme scheme)
{
    static const std::array<std::pair<QLatin1StringView, int>, 8> SIZES = {{
        {QLatin1StringView("radius"), x::design::metric::radius},
        {QLatin1StringView("radius-l"), x::design::metric::radius_l},
        {QLatin1StringView("ctl-h"), x::design::metric::ctl_h},
        {QLatin1StringView("head-h"), x::design::metric::head_h},
        {QLatin1StringView("fs-s"), x::design::metric::fs_s},
        {QLatin1StringView("fs-xs"), x::design::metric::fs_xs},
        {QLatin1StringView("h1"), x::design::metric::h1},
        {QLatin1StringView("h2"), x::design::metric::h2},
    }};
    const std::optional<x::design::Color> color = x::design::find_color(token.toStdString());

    if (color) return x::ui::color(scheme, *color).name();
    for (const auto &[name, size]: SIZES)
        if (token == name) return QString::number(size) + "px";
    if (token == QLatin1StringView("danger-hover")) {
        const QColor danger = x::ui::color(scheme, x::design::Color::Danger);
        return (scheme == x::design::Scheme::Dark ? danger.lighter(110) : danger.darker(112)).name();
    }
    if (token == QLatin1StringView("info")) {
        const x::design::Rgb blue = x::design::terminal_color(scheme, 4); // the one of the terminal interfaces
        return QColor(blue.r, blue.g, blue.b).name();
    }
    if (token == QLatin1StringView("mono")) return x::ui::monospace_family();
    if (token.startsWith(QLatin1StringView("glyph-"))) return x::ui::sheets::glyph_file(token.sliced(6), scheme);
    return {};
}

QString x::ui::expand_style(QString style, const x::design::Scheme scheme)
{
    QString expanded;
    qsizetype at = 0;

    expanded.reserve(style.size());
    while (at < style.size()) {
        const qsizetype found = style.indexOf(u'@', at);
        if (found < 0) break;

        qsizetype end = found + 1;
        while (end < style.size() && (style[end].isLetterOrNumber() || style[end] == u'-'))
            ++end;

        const QString value = value_of(style.sliced(found + 1, end - found - 1), scheme);
        expanded += style.sliced(at, found - at);
        expanded += value.isEmpty() ? style.sliced(found, end - found) : value;
        at = end;
    }
    expanded += style.sliced(at);
    return expanded;
}

QString x::ui::style_sheet(const x::design::Scheme scheme) // xstyle: ignore CPP-SINGLE-STATEMENT (uses the private sheets.hpp)
{
    return x::ui::expand_style(x::ui::sheets::base() + x::ui::sheets::inputs() + x::ui::sheets::views(), scheme);
}
