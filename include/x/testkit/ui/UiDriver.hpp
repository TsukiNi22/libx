/*******************************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file UiDriver.hpp

File Description:
##  Drives the widgets of a Qt window as a user, and reads them
\*******************************************************************************/

#ifndef X_TESTKIT_UIDRIVER_H
    #define X_TESTKIT_UIDRIVER_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <QApplication>              // QApplication
    #include <string_view>               // std::string_view
    #include <functional>                // std::function
    #include <filesystem>                // std::filesystem::path
    #include <QPointer>                  // QPointer
    #include <QWidget>                   // QWidget
    #include <chrono>                    // std::chrono::milliseconds
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * The user of a window, in the process of the test. A widget is named by its objectName, else its accessible
 * name, its text or its title (the first visible match). Events are real Qt events, the event loop is run after each
*/
class UiDriver {
    private:
        QPointer<QWidget> _window;

        // ---------- Pre-Function -------- //
        _nodiscard QWidget& window_(void) const; // throws InvalidAction once it is destroyed

    public:
        static constexpr std::chrono::milliseconds TIMEOUT{5000}; // of a wait, by default

        // ---------- Pre-Function -------- //
        /* search */
        _nodiscard QWidget* find(std::string_view target) const; // nullptr: none
        _nodiscard QWidget& get(std::string_view target) const; // throws UnknownKey

        /* actions */
        void click(std::string_view target); // throws InvalidAction when disabled or hidden
        void type(std::string_view target, std::string_view text); // focus, then key by key
        void press(std::string_view keys); // "Ctrl+K", "Tab", "Escape": to the widget with the focus
        void choose(std::string_view target, std::string_view item); // of a combo box or a list, throws UnknownKey
        x::app::Value run(const x::app::Value& command); // {"do": "click", "target": "ok"}: for a script

        /* reading */
        _nodiscard std::string value(std::string_view target) const; // text shown, "true" / "false" of a check box
        _nodiscard x::app::Value tree(void) const; // {"class", "name", "text", "enabled", "children"} of what is visible
        void screenshot(const std::filesystem::path& file) const; // PNG, throws Write
        _nodiscard bool wait(const std::function<bool(void)>& done, const std::chrono::milliseconds timeout = TIMEOUT) const;
        _nodiscard bool waitText(std::string_view text, const std::chrono::milliseconds timeout = TIMEOUT) const;

        /* accessibility */
        _nodiscard std::vector<std::string> tabOrder(void); // names of the widgets Tab goes through
        _nodiscard std::vector<std::string> unnamed(void) const; // classes of the focusable widgets without a name

        // ---------- Constructor --------- //
        explicit UiDriver(QWidget& window); // shown when it is not
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The application of the tests, made at the first call: without a display ("offscreen") unless one is asked
_nodiscard QApplication& test_application(void);

} // namespace end

#endif /* X_TESTKIT_UIDRIVER_H */
