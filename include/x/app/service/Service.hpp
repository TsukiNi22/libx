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
##  @file Service.hpp

File Description:
##  User service of an application
\**************************************************************/

#ifndef X_APP_SERVICE_H
    #define X_APP_SERVICE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <utility>          // std::pair
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// A systemd user unit
struct Unit {
    std::string description;
    std::vector<std::string> command; // program (absolute path) and its arguments
    std::vector<std::pair<std::string, std::string>> environment; // <name, value>
    std::vector<std::string> after;
    std::string partOf; // empty: none
    std::string wantedBy = "graphical-session.target";
    std::string restart = "on-failure";
    int restartSeconds = 10;
    std::optional<int> nice;
};

// A systemd user timer and the program it starts. At least one of onCalendar, onStartup and onActive
struct Timer {
    std::string description;
    std::vector<std::string> onCalendar; // each as OnCalendar= of systemd: "daily", "*-*-* 03:00:00"
    std::string onStartup; // as OnStartupSec=, once after the start of the user's systemd: "5min", empty: none
    std::string onActive; // as OnUnitActiveSec=, again after each run: "6h", empty: none. Alone: first run after it
    bool persistent = true; // onCalendar: a run missed while the machine was off is made at the next start
    std::vector<std::string> command; // program (absolute path) and its arguments
    int randomDelaySeconds = 0; // spreads each start, 0: none
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The user service of an application (systemd, Linux). Windows and macOS have none: every call but installed()
 * and file() throws InvalidAction
*/
class Service {
    private:
        std::string _name;
        std::string _systemctl;

    public:
        // ---------- Pre-Function -------- //
        void install(const x::app::Unit& unit) const; // written and reloaded, not enabled, replaces the timer of this name
        void remove(void) const; // disabled, stopped, deleted
        bool control(std::string_view verb) const; // start, stop, restart, enable, disable; false: refused by systemctl
        _nodiscard bool active(void) const;
        _nodiscard bool failed(void) const; // gave up: crashed or not started, until the next start or reset-failed
        _nodiscard bool installed(void) const;
        _nodiscard std::filesystem::path file(void) const;

        /* timer: <name>.timer beside <name>.service, apart from the unit of install() */
        bool installTimer(const x::app::Timer& timer) const; // written, enabled and started, false: refused by systemctl
        void removeTimer(void) const; // disabled, stopped, both files deleted
        _nodiscard bool timerInstalled(void) const;
        _nodiscard std::filesystem::path timerFile(void) const;

        // ---------- Constructor --------- //
        explicit Service(std::string name, std::string systemctl = "systemctl"); // name without ".service"
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* text of the files: throws InvalidArgument on a line break in a word */
_nodiscard std::string unit_text(const x::app::Unit& unit);
_nodiscard std::string timer_text(const x::app::Timer& timer); // the .timer file
_nodiscard std::string timer_service_text(const x::app::Timer& timer); // the .service file it starts, run once each time
_nodiscard std::string launch_agent(const std::string& label, const std::vector<std::string>& command); // plist of macOS, started with the session
_nodiscard std::string desktop_entry(const std::string& name, const std::vector<std::string>& command, const std::string& description);
void check_name(const std::string& name); // a file name, not a path: throws InvalidArgument

} // namespace end

#endif /* X_APP_SERVICE_H */
