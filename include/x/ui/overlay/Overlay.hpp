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
##  @file Overlay.hpp

File Description:
##  Cursors, lines and frames of agents drawn over the desktop, clicks go through
\**************************************************************/

#ifndef X_UI_OVERLAY_H
    #define X_UI_OVERLAY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <functional>       // std::function
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint64_t
    #include <QWidget>          // QWidget
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <QColor>           // QColor
    #include <QPoint>           // QPoint
    #include <QRect>            // QRect

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class CursorStyle {
    Name, // the name on the arrow, the line under it
    Frame, // the arrow, a frame around the window, the line above it
    List, // a number on the arrow, the list in a corner
    NameFrame, // the name and the line on the arrow, a frame without text
    All, // number and name on the arrow, a frame, the line in the list
};

enum class PillAction {
    ToggleCursors,
    ShowDesktops,
    Stop,
};

//----------------------------------------------------------------//
/* STRUCT */
struct AgentCursor {
    std::string id;
    std::string name;
    QColor color;
    QPoint at; // desktop pixels
    std::string line; // what it does, shown once
    std::uint64_t window = 0; // the one it works in, 0: none
    QRect frame; // of that window, empty: none
};

// The small counter in a corner, opening on hover
struct Pill {
    int agents = 0;
    bool cursorsHidden = false;
    int desktops = 0; // hidden desktops
};

//----------------------------------------------------------------//
/* CLASS */

// On every monitor, above the other windows, needs a QApplication
class Overlay {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        void setStyle(const x::ui::CursorStyle style);
        void set(const std::vector<x::ui::AgentCursor>& cursors);
        void setPill(const std::optional<x::ui::Pill>& pill); // nullopt: none
        void onPill(std::function<void(x::ui::PillAction)> pressed);
        _nodiscard bool hiddenFromCapture(void) const; // false: the caller masks areas() in its pictures
        _nodiscard std::vector<QRect> areas(void) const; // drawn now, desktop pixels

        // ---------- Constructor --------- //
        Overlay(void);

        // ----------- Destructor --------- //
        ~Overlay();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// true: the system keeps the widget out of screen pictures (KDE 6.6, Hyprland, Windows), false: mask it
_nodiscard bool hide_from_capture(QWidget* widget);

} // namespace end

#endif /* X_UI_OVERLAY_H */
