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
##  @file tooltip.hpp

File Description:
##  A tooltip never stays on the screen
\**************************************************************/

#ifndef X_UI_TOOLTIP_H
    #define X_UI_TOOLTIP_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold
    #include <QElapsedTimer>    // QElapsedTimer
    #include <QPointer>         // QPointer
    #include <QObject>          // QObject
    #include <QWidget>          // QWidget
    #include <QTimer>           // QTimer
    #include <QEvent>           // QEvent

namespace x::ui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Qt keeps a tooltip while the pointer has not moved inside its widget: it stays when the window loses the focus,
 * moves or when a touch screen is used. This filter closes it then, and after a while in any case
*/
class TooltipGuard final: public QObject {
    private:
        QTimer _watch;
        QElapsedTimer _shown;
        QPointer<QWidget> _owner; // under the pointer when the tooltip came

        // ---------- Pre-Function -------- //
        void check_(void);
        void close_(void);

    public:
        static constexpr int WATCH_MS = 250; // check of the pointer while a tooltip is shown
        static constexpr int MAX_MS = 8000; // a tooltip never stays longer

        // ---------- Pre-Function -------- //
        bool eventFilter(QObject* watched, QEvent* event) override;

        // ---------- Constructor --------- //
        explicit TooltipGuard(QObject* parent);
};

} // namespace end

#endif /* X_UI_TOOLTIP_H */
