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
##  @file layout.hpp

File Description:
##  Where the cursors, lines and frames of the overlay are drawn on a screen
\**************************************************************/

#ifndef X_UI_OVERLAY_LAYOUT_H
    #define X_UI_OVERLAY_LAYOUT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "x/ui/overlay/Overlay.hpp" // x::ui::AgentCursor, x::ui::CursorStyle
    #include <QString>                  // QString
    #include <vector>                   // std::vector
    #include <QColor>                   // QColor
    #include <QPoint>                   // QPoint
    #include <QRect>                    // QRect
    #include <QSize>                    // QSize
    #include <QFont>                    // QFont

namespace x::ui::overlay { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Shape {
    Arrow,
    Tag, // lines of text in a box of the color
    Frame, // around a window
    List, // a row per agent, in a corner
};

//----------------------------------------------------------------//
/* STRUCT */
struct Screen {
    QPoint origin; // desktop pixels of its top left corner
    QSize size; // logical
    double factor = 1.0; // desktop pixels per logical one
    double scale = 1.0; // of what is drawn
    bool primary = false; // the list is on it
};

struct Row {
    QColor color;
    QString text;
};

// One thing drawn, in the logical coordinates of its screen
struct Mark {
    x::ui::overlay::Shape shape = x::ui::overlay::Shape::Arrow;
    QRect rect;
    QColor color;
    std::vector<x::ui::overlay::Row> rows; // Tag: its lines, List: one per agent
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard QFont overlay_font(const double scale);
_nodiscard std::vector<x::ui::overlay::Mark> layout(const x::ui::overlay::Screen& screen,
    const std::vector<x::ui::AgentCursor>& cursors, const x::ui::CursorStyle style);
_nodiscard std::vector<QRect> covered(const x::ui::overlay::Screen& screen, const std::vector<x::ui::overlay::Mark>& marks); // desktop pixels
_nodiscard inline int frame_width(const double scale) {return static_cast<int>(3 * scale + 0.5);};

} // namespace end

#endif /* X_UI_OVERLAY_LAYOUT_H */
