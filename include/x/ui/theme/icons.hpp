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
##  @file icons.hpp

File Description:
##  Icons painted in the colors of the theme, no image file
\**************************************************************/

#ifndef X_UI_ICONS_H
    #define X_UI_ICONS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <QPixmap>          // QPixmap
    #include <QColor>           // QColor
    #include <QIcon>            // QIcon

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Icon {
    ThemeAuto,
    ThemeLight,
    ThemeDark,
    Check,
    ChevronUp,
    ChevronDown,
    Close,
    Copy,
    Search,
    Settings,
    Devices,
    Warning,
    Help,
    Overview,
    Screen,
    Logs,
    Refresh,
    Shield,
    Terminal,
    Power,
    Control,
    Fullscreen,
    Fit,
    Keyboard,
    Clipboard,
    Lock,
    Qr,
    Scan,
    Phone,
    Folder,
    File,
    Plus,
    Trash,
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Invalid color: the text color of the theme
_nodiscard QPixmap icon_pixmap(const x::ui::Icon icon, const QColor& color = QColor(), const int size = 16, const double ratio = 1.0);
_nodiscard QIcon make_icon(const x::ui::Icon icon, const QColor& color = QColor()); // 16 and 32 px
_nodiscard QPixmap dot_pixmap(const QColor& color, const int size = 12); // status dot
_nodiscard std::optional<x::ui::Icon> find_icon(std::string_view name); // "refresh", "theme-dark", nullopt: unknown

} // namespace end

#endif /* X_UI_ICONS_H */
