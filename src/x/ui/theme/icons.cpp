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
#include <QRectF>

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
    }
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
