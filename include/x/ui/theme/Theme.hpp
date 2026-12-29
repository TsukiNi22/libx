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
##  @file Theme.hpp

File Description:
##  Look of the Qt applications: the colors of x::design, light, dark or the one of the system
\**************************************************************/

#ifndef X_UI_THEME_H
    #define X_UI_THEME_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include "x/design/colors.hpp" // x::design::Mode, Scheme, Color
    #include "x/design/Texts.hpp"  // x::design::Language
    #include <QApplication>        // QApplication
    #include <functional>          // std::function
    #include <QString>             // QString
    #include <QColor>              // QColor

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Look of the whole application (Fusion style, palette and style sheet). Mode::Auto follows the desktop when it
 * switches. State of the process: one application, one theme
*/
class Theme {
    public:
        // ---------- Pre-Function -------- //
        /* setup */
        static void apply(QApplication& app, const x::design::Mode mode, const QString& extra = ""); // extra: style sheet of the application, with the "@token" of the design
        static void setMode(const x::design::Mode mode); // after apply()
        static void setLanguage(const x::design::Language language); // of Qt's own words (OK, Cancel...), the system's one until then
        static void onChange(QObject* context, std::function<void(void)> changed); // dropped with `context`: to paint icons again

        /* getter */
        _nodiscard static x::design::Mode mode(void);
        _nodiscard static x::design::Scheme scheme(void); // the one shown, Dark before apply()
        _nodiscard static QColor color(const x::design::Color name);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard QColor color(const x::design::Scheme scheme, const x::design::Color name);
_nodiscard QString monospace_family(void); // the first installed of design/metrics.json

/* style sheet */
_nodiscard QString expand_style(QString style, const x::design::Scheme scheme); // "@accent", "@radius", "@mono"... replaced
_nodiscard QString style_sheet(const x::design::Scheme scheme); // of every common widget

} // namespace end

#endif /* X_UI_THEME_H */
