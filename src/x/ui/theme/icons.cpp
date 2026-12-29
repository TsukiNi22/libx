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
##  @file icons.cpp

File Description:
##  Icons drawn in the color of the theme, on a 16 x 16 grid
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/theme/icons.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QPainterPath>
#include <QPainter>
#include <QPointF>
#include <utility>
#include <QRectF>
#include <array>

static void draw_line(QPainter& p, const std::initializer_list<QPointF> points)
{
    p.drawPolyline(points.begin(), static_cast<int>(points.size()));
}

static void draw_dot(QPainter& p, const QPointF& at, const double radius)
{
    p.save();
    p.setBrush(p.pen().color());
    p.setPen(Qt::NoPen);
    p.drawEllipse(at, radius, radius);
    p.restore();
}

static void draw_theme(QPainter& p, const x::ui::Icon icon)
{
    if (icon == x::ui::Icon::ThemeAuto) {
        QPainterPath half;
        half.moveTo(8, 2.5);
        half.arcTo(QRectF(2.5, 2.5, 11, 11), 90, -180);
        p.drawEllipse(QRectF(2.5, 2.5, 11, 11));
        p.fillPath(half, p.pen().color());
        return;
    }
    if (icon == x::ui::Icon::ThemeDark) {
        // A disc minus an offset one: the crescent
        QPainterPath moon;
        QPainterPath shade;
        moon.addEllipse(QRectF(2.5, 2.5, 11, 11));
        shade.addEllipse(QRectF(6.0, 0.5, 10, 10));
        p.fillPath(moon.subtracted(shade), p.pen().color());
        return;
    }
    p.drawEllipse(QPointF(8, 8), 3.0, 3.0);
    for (int ray = 0; ray < 8; ++ray) {
        p.save();
        p.translate(8, 8);
        p.rotate(ray * 45.0);
        p.drawLine(QPointF(0, -5.2), QPointF(0, -6.8));
        p.restore();
    }
}

static void draw_rects(QPainter& p, const std::initializer_list<QRectF> rects)
{
    for (const QRectF& rect: rects)
        p.drawRect(rect);
}

// The icons of the screens of the applications: windows, their tools, pairing
static void draw_app_icon(QPainter& p, const x::ui::Icon icon)
{
    switch (icon) {
        case x::ui::Icon::Overview:
            draw_rects(p, {{2.5, 2.5, 4.5, 4.5}, {9.0, 2.5, 4.5, 4.5}, {2.5, 9.0, 4.5, 4.5}, {9.0, 9.0, 4.5, 4.5}});
            break;
        case x::ui::Icon::Screen:
            p.drawRect(QRectF(2.0, 3.0, 12.0, 8.0));
            p.drawLine(QPointF(6, 13.5), QPointF(10, 13.5));
            p.drawLine(QPointF(8, 11), QPointF(8, 13.5));
            break;
        case x::ui::Icon::Logs:
            for (const double y: {3.5, 6.5, 9.5, 12.5}) {
                p.drawLine(QPointF(5.5, y), QPointF(13.5, y));
                draw_dot(p, {2.75, y}, 0.9);
            }
            break;
        case x::ui::Icon::Refresh:
            p.drawArc(QRectF(3, 3, 10, 10), 30 * 16, 290 * 16);
            draw_line(p, {{11.5, 2.0}, {12.5, 5.0}, {9.5, 5.5}});
            break;
        case x::ui::Icon::Shield: {
            QPainterPath shield;
            shield.moveTo(8, 1.5);
            shield.lineTo(13.5, 3.5);
            shield.cubicTo(13.5, 9.5, 11, 13, 8, 14.5);
            shield.cubicTo(5, 13, 2.5, 9.5, 2.5, 3.5);
            shield.closeSubpath();
            p.drawPath(shield);
            draw_line(p, {{5.5, 8.0}, {7.25, 9.75}, {10.75, 6.25}});
            break;
        }
        case x::ui::Icon::Terminal:
            p.drawRect(QRectF(1.5, 2.5, 13.0, 11.0));
            draw_line(p, {{4.0, 6.0}, {6.0, 8.0}, {4.0, 10.0}});
            p.drawLine(QPointF(7.5, 10.5), QPointF(11, 10.5));
            break;
        case x::ui::Icon::Power:
            p.drawArc(QRectF(3, 3.5, 10, 10), 120 * 16, 300 * 16);
            p.drawLine(QPointF(8, 2), QPointF(8, 8));
            break;
        case x::ui::Icon::Control:
            draw_line(p, {{4.0, 2.0}, {12.0, 9.0}, {8.25, 9.25}, {10.5, 13.5}, {8.75, 14.25}, {6.75, 10.0}, {4.0, 12.5}, {4.0, 2.0}});
            break;
        case x::ui::Icon::Fullscreen:
            draw_line(p, {{2.0, 5.5}, {2.0, 2.0}, {5.5, 2.0}});
            draw_line(p, {{10.5, 2.0}, {14.0, 2.0}, {14.0, 5.5}});
            draw_line(p, {{14.0, 10.5}, {14.0, 14.0}, {10.5, 14.0}});
            draw_line(p, {{5.5, 14.0}, {2.0, 14.0}, {2.0, 10.5}});
            break;
        case x::ui::Icon::Fit:
            p.drawRect(QRectF(2.0, 3.5, 12.0, 9.0));
            draw_line(p, {{4.5, 7.0}, {4.5, 5.5}, {6.0, 5.5}});
            draw_line(p, {{11.5, 9.0}, {11.5, 10.5}, {10.0, 10.5}});
            break;
        case x::ui::Icon::Keyboard:
            p.drawRect(QRectF(1.5, 4.0, 13.0, 8.0));
            for (const double x: {3.75, 6.5, 9.5, 12.25})
                draw_dot(p, {x, 6.5}, 0.8);
            p.drawLine(QPointF(5, 9.5), QPointF(11, 9.5));
            break;
        case x::ui::Icon::Clipboard:
            draw_rects(p, {{3.0, 3.0, 10.0, 11.5}, {5.5, 1.5, 5.0, 2.5}});
            p.drawLine(QPointF(5, 7.5), QPointF(11, 7.5));
            p.drawLine(QPointF(5, 10), QPointF(11, 10));
            break;
        case x::ui::Icon::Lock:
            p.drawRect(QRectF(3.5, 7.0, 9.0, 7.0));
            p.drawArc(QRectF(5, 2, 6, 7.5), 0, 180 * 16);
            p.drawLine(QPointF(5, 5.75), QPointF(5, 7));
            p.drawLine(QPointF(11, 5.75), QPointF(11, 7));
            break;
        case x::ui::Icon::Qr:
            // Three finder squares and a few modules
            draw_rects(p, {{2.0, 2.0, 4.5, 4.5}, {9.5, 2.0, 4.5, 4.5}, {2.0, 9.5, 4.5, 4.5}});
            for (const QRectF& module: {QRectF(3.5, 3.5, 1.5, 1.5), QRectF(11.0, 3.5, 1.5, 1.5), QRectF(3.5, 11.0, 1.5, 1.5),
                QRectF(9.0, 9.0, 2.0, 2.0), QRectF(12.5, 12.5, 2.0, 2.0), QRectF(12.5, 9.0, 2.0, 2.0)})
                p.fillRect(module, p.pen().color());
            break;
        case x::ui::Icon::Scan:
            p.drawArc(QRectF(2, 2, 12, 12), 45 * 16, 90 * 16);
            p.drawArc(QRectF(4.5, 4.5, 7, 7), 45 * 16, 90 * 16);
            draw_dot(p, {8.0, 10.0}, 1.2);
            break;
        case x::ui::Icon::Phone:
            p.drawRect(QRectF(5.0, 1.5, 6.0, 13.0));
            p.drawLine(QPointF(7.25, 12.5), QPointF(8.75, 12.5));
            break;
        case x::ui::Icon::Folder:
            draw_line(p, {{1.5, 3.5}, {6.0, 3.5}, {7.5, 5.0}, {14.5, 5.0}, {14.5, 13.0}, {1.5, 13.0}, {1.5, 3.5}});
            break;
        case x::ui::Icon::File:
            draw_line(p, {{3.5, 1.5}, {9.5, 1.5}, {12.5, 4.5}, {12.5, 14.5}, {3.5, 14.5}, {3.5, 1.5}});
            draw_line(p, {{9.5, 1.5}, {9.5, 4.5}, {12.5, 4.5}});
            break;
        case x::ui::Icon::Plus:
            p.drawLine(QPointF(8, 3), QPointF(8, 13));
            p.drawLine(QPointF(3, 8), QPointF(13, 8));
            break;
        case x::ui::Icon::Trash:
            p.drawLine(QPointF(2.5, 4), QPointF(13.5, 4));
            draw_line(p, {{6.0, 4.0}, {6.0, 2.0}, {10.0, 2.0}, {10.0, 4.0}});
            draw_line(p, {{4.0, 4.0}, {4.75, 14.0}, {11.25, 14.0}, {12.0, 4.0}});
            p.drawLine(QPointF(6.75, 6.5), QPointF(6.75, 11.5));
            p.drawLine(QPointF(9.25, 6.5), QPointF(9.25, 11.5));
            break;
        default:
            break;
    }
}

static void draw_icon(QPainter& p, const x::ui::Icon icon)
{
    switch (icon) {
        case x::ui::Icon::ThemeAuto:
        case x::ui::Icon::ThemeLight:
        case x::ui::Icon::ThemeDark:
            draw_theme(p, icon);
            break;
        case x::ui::Icon::Check:
            draw_line(p, {{3.5, 8.5}, {6.5, 11.5}, {12.5, 4.5}});
            break;
        case x::ui::Icon::ChevronUp:
            draw_line(p, {{4.0, 10.0}, {8.0, 5.5}, {12.0, 10.0}});
            break;
        case x::ui::Icon::ChevronDown:
            draw_line(p, {{4.0, 6.0}, {8.0, 10.5}, {12.0, 6.0}});
            break;
        case x::ui::Icon::Close:
            p.drawLine(QPointF(4, 4), QPointF(12, 12));
            p.drawLine(QPointF(12, 4), QPointF(4, 12));
            break;
        case x::ui::Icon::Copy:
            p.drawRect(QRectF(5.5, 5.5, 8, 8));
            draw_line(p, {{10.5, 2.5}, {2.5, 2.5}, {2.5, 10.5}});
            break;
        case x::ui::Icon::Search:
            p.drawEllipse(QPointF(7, 7), 4.5, 4.5);
            p.drawLine(QPointF(10.4, 10.4), QPointF(13.5, 13.5));
            break;
        case x::ui::Icon::Settings:
            for (const double y: {4.0, 8.0, 12.0})
                p.drawLine(QPointF(2.5, y), QPointF(13.5, y));
            draw_dot(p, {10.0, 4.0}, 1.9);
            draw_dot(p, {5.5, 8.0}, 1.9);
            draw_dot(p, {9.0, 12.0}, 1.9);
            break;
        case x::ui::Icon::Devices:
            p.drawRect(QRectF(1.5, 3.0, 9.5, 7.0));
            p.drawLine(QPointF(3.5, 13.0), QPointF(8.5, 13.0));
            p.drawRect(QRectF(11.0, 6.0, 3.5, 7.0));
            break;
        case x::ui::Icon::Warning:
            draw_line(p, {{8.0, 2.5}, {14.5, 13.5}, {1.5, 13.5}, {8.0, 2.5}});
            p.drawLine(QPointF(8, 6.5), QPointF(8, 9.5));
            draw_dot(p, {8.0, 11.7}, 0.9);
            break;
        case x::ui::Icon::Help:
            p.drawEllipse(QPointF(8, 8), 6.5, 6.5);
            draw_line(p, {{6.0, 6.0}, {7.0, 4.8}, {9.0, 4.8}, {10.0, 6.0}, {9.5, 7.5}, {8.0, 8.5}, {8.0, 9.5}});
            draw_dot(p, {8.0, 11.5}, 0.9);
            break;
        default:
            draw_app_icon(p, icon);
            break;
    }
}

_nodiscard std::optional<x::ui::Icon> x::ui::find_icon(std::string_view name)
{
    static constexpr std::array<std::pair<std::string_view, x::ui::Icon>, 33> NAMES = {{
        {"theme-auto", x::ui::Icon::ThemeAuto},
        {"theme-light", x::ui::Icon::ThemeLight},
        {"theme-dark", x::ui::Icon::ThemeDark},
        {"check", x::ui::Icon::Check},
        {"chevron-up", x::ui::Icon::ChevronUp},
        {"chevron-down", x::ui::Icon::ChevronDown},
        {"close", x::ui::Icon::Close},
        {"copy", x::ui::Icon::Copy},
        {"search", x::ui::Icon::Search},
        {"settings", x::ui::Icon::Settings},
        {"devices", x::ui::Icon::Devices},
        {"warning", x::ui::Icon::Warning},
        {"help", x::ui::Icon::Help},
        {"overview", x::ui::Icon::Overview},
        {"screen", x::ui::Icon::Screen},
        {"logs", x::ui::Icon::Logs},
        {"refresh", x::ui::Icon::Refresh},
        {"shield", x::ui::Icon::Shield},
        {"terminal", x::ui::Icon::Terminal},
        {"power", x::ui::Icon::Power},
        {"control", x::ui::Icon::Control},
        {"fullscreen", x::ui::Icon::Fullscreen},
        {"fit", x::ui::Icon::Fit},
        {"keyboard", x::ui::Icon::Keyboard},
        {"clipboard", x::ui::Icon::Clipboard},
        {"lock", x::ui::Icon::Lock},
        {"qr", x::ui::Icon::Qr},
        {"scan", x::ui::Icon::Scan},
        {"phone", x::ui::Icon::Phone},
        {"folder", x::ui::Icon::Folder},
        {"file", x::ui::Icon::File},
        {"plus", x::ui::Icon::Plus},
        {"trash", x::ui::Icon::Trash},
    }};

    for (const auto &[text, icon]: NAMES)
        if (text == name) return icon;
    return std::nullopt;
}

QPixmap x::ui::icon_pixmap(const x::ui::Icon icon, const QColor& color, const int size, const double ratio)
{
    const int pixels = static_cast<int>(size * ratio);
    QPixmap pixmap(pixels, pixels);

    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(pixels / 16.0, pixels / 16.0);
    p.setPen(QPen(color.isValid() ? color : x::ui::Theme::color(x::design::Color::Text), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    draw_icon(p, icon);
    p.end();
    pixmap.setDevicePixelRatio(ratio);
    return pixmap;
}

QIcon x::ui::make_icon(const x::ui::Icon icon, const QColor& color)
{
    QIcon made;

    made.addPixmap(x::ui::icon_pixmap(icon, color, 16));
    made.addPixmap(x::ui::icon_pixmap(icon, color, 32));
    return made;
}

QPixmap x::ui::dot_pixmap(const QColor& color, const int size)
{
    QPixmap pixmap(size, size);

    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    p.drawEllipse(QRectF(1, 1, size - 2, size - 2));
    return pixmap;
}
