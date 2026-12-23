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
##  @file keyboard.hpp

File Description:
##  Keyboard of every window: shortcuts of the design, buttons and rows of buttons, tooltips
\**************************************************************/

#ifndef X_UI_KEYBOARD_H
    #define X_UI_KEYBOARD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "x/design/shortcuts.hpp"   // x::design::Shortcut
    #include "x/design/Texts.hpp"       // x::design::Texts
    #include <QApplication>             // QApplication
    #include <QKeySequence>             // QKeySequence
    #include <string_view>              // std::string_view
    #include <functional>               // std::function
    #include <QWidget>                  // QWidget
    #include <QDialog>                  // QDialog
    #include <vector>                   // std::vector
    #include <QList>                    // QList

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * Once per application: Enter / Return clicks the focused button (or opens its menu), the arrows, Home and End move
 * along a toolbar or a segmented choice, the buttons of the toolbars are reached with Tab, a tooltip never stays
*/
void install_keyboard(QApplication& app);

/* shortcuts */
_nodiscard QList<QKeySequence> key_sequences(std::string_view keys); // "Ctrl+Q; F10"
void add_shortcut(QWidget* window, const x::design::Shortcut& shortcut, std::function<void(void)> run);
void add_shortcut(QWidget* window, std::string_view id, std::function<void(void)> run); // of the design, throws UnknownKey
_nodiscard QDialog* make_shortcuts_dialog(const x::design::Texts& texts, const std::vector<x::design::Shortcut>& shortcuts, QWidget* parent = nullptr); // the help of the keyboard

} // namespace end

#endif /* X_UI_KEYBOARD_H */
