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
##  @file Tray.hpp

File Description:
##  Icon of the system tray and its menu; no tray on the desktop: reported, the window stays the way in
\**************************************************************/

#ifndef X_UI_TRAY_H
    #define X_UI_TRAY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>       // _nodiscard
    #include "x/design/Texts.hpp"    // x::design::Texts
    #include <QSystemTrayIcon>       // QSystemTrayIcon
    #include <functional>            // std::function
    #include <QString>               // QString
    #include <QAction>               // QAction
    #include <QWidget>               // QWidget
    #include <memory>                // std::unique_ptr
    #include <QColor>                // QColor
    #include <QIcon>                 // QIcon
    #include <QMenu>                 // QMenu

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * "Show the window" first, then the actions of the application, then "Quit". A click on the icon shows the window.
 * Every method works without a tray: nothing is shown
*/
class Tray {
    private:
        std::unique_ptr<QMenu> _menu;
        QSystemTrayIcon _icon;
        QAction* _end = nullptr; // separator before "Quit": the actions are added before it
        QIcon _base; // without the status dot
        QWidget* _window = nullptr;

        // ---------- Pre-Function -------- //
        void raise_(void) const;

    public:
        // ---------- Pre-Function -------- //
        /* menu */
        QAction* add(const QString& text, std::function<void(void)> run);
        QAction* addCheck(const QString& text, const bool checked, std::function<void(bool)> changed);

        /* icon */
        void setStatus(const QColor& color); // dot on the icon, invalid: none
        bool show(void); // false: no tray on this desktop

        // ------------ Function ---------- //
        /* setter */
        inline void setTooltip(const QString& text)            {this->_icon.setToolTip(text);};
        void separate(void)                                    {(void)this->_menu->insertSeparator(this->_end);};
        void notify(const QString& title, const QString& text) {if (this->_icon.isVisible() && QSystemTrayIcon::supportsMessages()) this->_icon.showMessage(title, text, this->_base);};

        // ---------- Constructor --------- //
        Tray(const QIcon& icon, QWidget* window, const x::design::Texts& texts, std::function<void(void)> quit);
};

} // namespace end

#endif /* X_UI_TRAY_H */
