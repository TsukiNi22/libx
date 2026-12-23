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
##  @file controls.hpp

File Description:
##  Segmented choice, theme and language switches, toast and confirmation
\**************************************************************/

#ifndef X_UI_CONTROLS_H
    #define X_UI_CONTROLS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>         // _nodiscard
    #include "x/ui/widgets/basics.hpp" // x::ui::Tone, x::design::Texts
    #include "x/design/colors.hpp"     // x::design::Mode
    #include <functional>              // std::function
    #include <QString>                 // QString
    #include <QWidget>                 // QWidget
    #include <utility>                 // std::pair
    #include <vector>                  // std::vector

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Choices = std::vector<std::pair<QString, QString>>; // <id, label>

//----------------------------------------------------------------//
/* PROTOTYPE */
// One button per choice, side by side; the arrows move along it (see install_keyboard)
_nodiscard QWidget* make_segmented(const x::ui::Choices& choices, const QString& current, std::function<void(const QString& id)> chosen, QWidget* parent = nullptr);

/* switches */
_nodiscard QWidget* make_theme_switch(const x::design::Texts& texts, std::function<void(x::design::Mode)> saved, QWidget* parent = nullptr); // applies the theme, then `saved`
_nodiscard QWidget* make_language_switch(const x::design::Texts& texts, std::function<void(x::design::Language)> saved, QWidget* parent = nullptr); // the application rebuilds its texts

/* popups */
void show_toast(QWidget* window, const QString& text, const x::ui::Tone tone = x::ui::Tone::Normal, const int milliseconds = 3500); // at the bottom, read by screen readers
_nodiscard bool confirm(QWidget* parent, const x::design::Texts& texts, const QString& title, const QString& text, const bool danger = false); // danger: Cancel has the focus

} // namespace end

#endif /* X_UI_CONTROLS_H */
