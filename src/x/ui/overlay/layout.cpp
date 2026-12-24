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
##  @file layout.cpp

File Description:
##  Where the cursors, lines and frames of the overlay are drawn on a screen
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/overlay/layout.hpp"
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <map>

/* Sizes in logical pixels at the scale 1 */
static constexpr double TEXT = 12.0;
static constexpr double TEXT_MAX = 360.0; // a longer line is elided
static constexpr double PADDING = 6.0;
static constexpr double MARGIN = 12.0; // of the list to the corner

static int scaled(const double value, const double scale)
{
    return static_cast<int>(std::lround(value * scale));
}

static QPoint to_screen(const x::ui::overlay::Screen& screen, const QPoint& point)
{
    return {scaled(point.x() - screen.origin.x(), 1.0 / screen.factor), scaled(point.y() - screen.origin.y(), 1.0 / screen.factor)};
}

static QRect native_rect(const x::ui::overlay::Screen& screen)
{
    return {screen.origin, QSize(scaled(screen.size.width(), screen.factor), scaled(screen.size.height(), screen.factor))};
}

// The box of lines of text, its top left corner at (0, 0): no line, an empty rectangle
static QRect tag_box(std::vector<x::ui::overlay::Row>& rows, const x::ui::overlay::Screen& screen)
{
    const QFontMetrics metrics(x::ui::overlay::overlay_font(screen.scale));
    int width = 0;

    std::erase_if(rows, [](const x::ui::overlay::Row& row) {return row.text.isEmpty();});
    if (rows.empty()) return {};
    for (x::ui::overlay::Row& row: rows) {
        row.text = metrics.elidedText(row.text, Qt::ElideRight, scaled(TEXT_MAX, screen.scale));
        width = std::max(width, metrics.horizontalAdvance(row.text));
    }
    return {0, 0, width + scaled(2 * PADDING, screen.scale), static_cast<int>(rows.size()) * metrics.height() + scaled(PADDING, screen.scale)};
}

// Below the arrow on its right, on the other side near the edges of the screen
static QRect beside(const QPoint& tip, const QRect& box, const x::ui::overlay::Screen& screen)
{
    int x = tip.x() + scaled(12.0, screen.scale);
    int y = tip.y() + scaled(18.0, screen.scale);

    if (x + box.width() > screen.size.width()) x = tip.x() - box.width() - scaled(4.0, screen.scale);
    if (y + box.height() > screen.size.height()) y = tip.y() - box.height() - scaled(4.0, screen.scale);
    return box.translated(std::max(x, 0), std::max(y, 0));
}

_nodiscard QFont x::ui::overlay::overlay_font(const double scale)
{
    QFont font;

    font.setPixelSize(scaled(TEXT, scale));
    font.setWeight(QFont::DemiBold);
    return font;
}

_nodiscard std::vector<x::ui::overlay::Mark> x::ui::overlay::layout(const x::ui::overlay::Screen& screen,
    const std::vector<x::ui::AgentCursor>& cursors, const x::ui::CursorStyle style)
{
    using x::ui::CursorStyle;
    const bool framed = style == CursorStyle::Frame || style == CursorStyle::NameFrame || style == CursorStyle::All;
    const bool listed = style == CursorStyle::List || style == CursorStyle::All;
    const QRect desktop = native_rect(screen);
    std::vector<x::ui::overlay::Mark> marks;
    std::vector<x::ui::overlay::Row> list;
    std::map<std::uint64_t, int> above; // height already taken above each window

    for (std::size_t i = 0; i < cursors.size(); i++) {
        const x::ui::AgentCursor& cursor = cursors[i];
        const QString number = QString::number(i + 1);
        const QString name = QString::fromStdString(cursor.name).simplified();
        const QString line = QString::fromStdString(cursor.line).simplified();
        const bool window = !cursor.frame.isEmpty();

        if (framed && window && cursor.frame.intersects(desktop))
            marks.push_back({x::ui::overlay::Shape::Frame, QRect(to_screen(screen, cursor.frame.topLeft()),
                QSize(scaled(cursor.frame.width(), 1.0 / screen.factor), scaled(cursor.frame.height(), 1.0 / screen.factor))), cursor.color, {}});

        // Frame: the line above the window, by the arrow when there is none
        if (style == CursorStyle::Frame && window && desktop.contains(cursor.frame.topLeft())) {
            std::vector<x::ui::overlay::Row> rows = {{cursor.color, line}};
            const QRect box = tag_box(rows, screen);
            if (!rows.empty()) {
                const QPoint corner = to_screen(screen, cursor.frame.topLeft());
                int& taken = above[cursor.window];
                int y = corner.y() - box.height() - taken;
                if (y < 0) y = corner.y() + x::ui::overlay::frame_width(screen.scale) + taken; // inside the window
                taken += box.height();
                marks.push_back({x::ui::overlay::Shape::Tag, box.translated(std::max(corner.x(), 0), y), cursor.color, rows});
            }
        }

        if (listed) {
            const QString text = (style == CursorStyle::All) ? line : (line.isEmpty() ? name : name + ": " + line);
            if (!text.isEmpty()) list.push_back({cursor.color, number + "  " + text});
        }

        if (!desktop.contains(cursor.at)) continue;
        const QPoint tip = to_screen(screen, cursor.at);
        std::vector<x::ui::overlay::Row> rows;

        marks.push_back({x::ui::overlay::Shape::Arrow,
            QRect(tip.x() - 2, tip.y() - 2, scaled(13.0, screen.scale) + 4, scaled(20.0, screen.scale) + 4), cursor.color, {}});
        switch (style) {
            case CursorStyle::Name:
            case CursorStyle::NameFrame:
                rows = {{cursor.color, name}, {cursor.color, line}};
                break;
            case CursorStyle::Frame:
                if (!window) rows = {{cursor.color, line}};
                break;
            case CursorStyle::List:
                rows = {{cursor.color, number}};
                break;
            case CursorStyle::All:
                rows = {{cursor.color, name.isEmpty() ? number : number + "  " + name}};
                break;
        }
        const QRect box = tag_box(rows, screen);
        if (!rows.empty()) marks.push_back({x::ui::overlay::Shape::Tag, beside(tip, box, screen), cursor.color, rows});
    }

    // The list, in the bottom left corner of the main screen
    if (screen.primary && !list.empty()) {
        QRect box = tag_box(list, screen);
        box.setWidth(box.width() + scaled(14.0, screen.scale)); // the dot of each row
        box.moveTopLeft({scaled(MARGIN, screen.scale), std::max(screen.size.height() - box.height() - scaled(MARGIN, screen.scale), 0)});
        marks.push_back({x::ui::overlay::Shape::List, box, QColor(), list});
    }
    return marks;
}

// The part of a rectangle of the screen inside it, in desktop pixels
static void add_area(std::vector<QRect>& areas, const x::ui::overlay::Screen& screen, const QRect& rect)
{
    const QRect shown = rect.intersected(QRect(QPoint(0, 0), screen.size));

    if (shown.isEmpty()) return;
    const int left = static_cast<int>(std::floor(shown.x() * screen.factor));
    const int top = static_cast<int>(std::floor(shown.y() * screen.factor));
    const int right = static_cast<int>(std::ceil((shown.x() + shown.width()) * screen.factor));
    const int bottom = static_cast<int>(std::ceil((shown.y() + shown.height()) * screen.factor));
    areas.emplace_back(screen.origin.x() + left, screen.origin.y() + top, right - left, bottom - top);
}

_nodiscard std::vector<QRect> x::ui::overlay::covered(const x::ui::overlay::Screen& screen, const std::vector<x::ui::overlay::Mark>& marks)
{
    std::vector<QRect> areas;

    for (const x::ui::overlay::Mark& mark: marks) {
        if (mark.shape != x::ui::overlay::Shape::Frame) {
            add_area(areas, screen, mark.rect);
            continue;
        }

        // Only its sides: the window inside stays visible
        const int width = x::ui::overlay::frame_width(screen.scale);
        add_area(areas, screen, {mark.rect.x(), mark.rect.y(), mark.rect.width(), width});
        add_area(areas, screen, {mark.rect.x(), mark.rect.y() + mark.rect.height() - width, mark.rect.width(), width});
        add_area(areas, screen, {mark.rect.x(), mark.rect.y(), width, mark.rect.height()});
        add_area(areas, screen, {mark.rect.x() + mark.rect.width() - width, mark.rect.y(), width, mark.rect.height()});
    }
    return areas;
}
