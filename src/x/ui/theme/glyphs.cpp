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
##  @file glyphs.cpp

File Description:
##  Image files of the glyphs of the style sheet (a style sheet only takes files)
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/sheets.hpp"
#include "x/ui/theme/Theme.hpp"
#include "x/ui/theme/icons.hpp"
#include <QTemporaryDir>
#include <QFile>

QString x::ui::sheets::glyph_file(const QString& glyph, const x::design::Scheme scheme)
{
    static const QTemporaryDir folder; // private, removed at the exit
    const bool off = glyph.endsWith(QLatin1StringView("-off"));
    const QString name = off ? glyph.chopped(4) : glyph;
    x::ui::Icon icon = x::ui::Icon::Check;
    x::design::Color color = x::design::Color::AccentText;

    if (name == QLatin1StringView("down")) icon = x::ui::Icon::ChevronDown;
    else if (name == QLatin1StringView("up")) icon = x::ui::Icon::ChevronUp;
    else if (name != QLatin1StringView("check")) return {};
    if (name != QLatin1StringView("check")) color = off ? x::design::Color::Border : x::design::Color::Text;
    else if (off) color = x::design::Color::Muted;

    const QString base = folder.path() + u'/' + glyph + (scheme == x::design::Scheme::Dark ? "-dark" : "-light");
    if (!QFile::exists(base + ".png")) {
        const QColor ink = x::ui::color(scheme, color);
        (void)x::ui::icon_pixmap(icon, ink, 16, 1.0).save(base + ".png", "PNG");
        (void)x::ui::icon_pixmap(icon, ink, 16, 2.0).save(base + "@2x.png", "PNG");
    }
    return base + ".png";
}
