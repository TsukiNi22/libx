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
##  @file text.cpp

File Description:
##  Texts of the service and autostart files
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Service.hpp"

// One line of a unit or desktop file: a line break would add keys
static const std::string& one_line(const std::string& text)
{
    if (text.find_first_of(std::string_view("\n\r\0", 3)) != std::string::npos)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "line break in: " + text);
    return text;
}

// systemd: "%" specifiers and, in ExecStart, "$" variables
static std::string unit_word(const std::string& word, const bool command)
{
    std::string result;

    for (const char c: one_line(word)) {
        if (c == '\\' || c == '"') result += '\\';
        if (c == '%' || (c == '$' && command)) result += c;
        result += c;
    }
    if (!word.empty() && word.find_first_of(" \t\"'\\;") == std::string::npos) return result;
    return "\"" + result + "\"";
}

// Desktop entry specification: quoting of Exec, then the escape of the string values (backslash doubled)
static std::string exec_word(const std::string& word)
{
    std::string quoted;
    std::string result;

    for (const char c: one_line(word)) {
        if (std::string_view("\"`$\\").find(c) != std::string_view::npos) quoted += '\\';
        if (c == '%') quoted += c;
        quoted += c;
    }
    if (word.empty() || word.find_first_of(" \t\"'\\><~|&;$*?#()`") != std::string::npos) quoted = "\"" + quoted + "\"";
    for (const char c: quoted) {
        if (c == '\\') result += c;
        result += c;
    }
    return result;
}

// Text of an XML element
static std::string xml_text(const std::string& text)
{
    std::string result;

    for (const char c: one_line(text)) {
        if (c == '&') result += "&amp;";
        else if (c == '<') result += "&lt;";
        else if (c == '>') result += "&gt;";
        else result += c;
    }
    return result;
}

void x::app::check_name(const std::string& name)
{
    if (name.empty() || name.starts_with('.') || one_line(name).find_first_of("/\\") != std::string::npos)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "name: " + name);
}

std::string x::app::unit_text(const x::app::Unit& unit)
{
    std::string text = "[Unit]\nDescription=" + one_line(unit.description) + "\n";
    std::string exec;

    if (unit.command.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unit without command");
    for (const std::string& target: unit.after)
        text += "After=" + one_line(target) + "\n";
    if (!unit.partOf.empty()) text += "PartOf=" + one_line(unit.partOf) + "\n";

    for (const std::string& word: unit.command)
        exec += (exec.empty() ? "" : " ") + unit_word(word, true);
    text += "\n[Service]\nExecStart=" + exec + "\n";
    for (const auto &[name, value]: unit.environment)
        text += "Environment=" + unit_word(name + "=" + value, false) + "\n";
    text += "Restart=" + one_line(unit.restart) + "\nRestartSec=" + std::to_string(unit.restartSeconds) + "\n";
    if (unit.nice.has_value()) text += "Nice=" + std::to_string(*unit.nice) + "\n";

    return text + "\n[Install]\nWantedBy=" + one_line(unit.wantedBy) + "\n";
}

std::string x::app::timer_text(const x::app::Timer& timer)
{
    if (timer.onCalendar.empty() && timer.onStartup.empty() && timer.onActive.empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "timer without time");

    std::string text = "[Unit]\nDescription=" + one_line(timer.description) + "\n\n[Timer]\n";

    if (!timer.onStartup.empty()) text += "OnStartupSec=" + one_line(timer.onStartup) + "\n";
    // Nothing else starts the unit a first time: OnUnitActiveSec alone would never run
    if (!timer.onActive.empty() && timer.onStartup.empty() && timer.onCalendar.empty()) text += "OnActiveSec=" + one_line(timer.onActive) + "\n";
    if (!timer.onActive.empty()) text += "OnUnitActiveSec=" + one_line(timer.onActive) + "\n";
    for (const std::string& line: timer.onCalendar) {
        // systemd: an empty OnCalendar= drops the ones before it
        if (line.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "timer with an empty time");
        text += "OnCalendar=" + one_line(line) + "\n";
    }
    if (timer.persistent && !timer.onCalendar.empty()) text += "Persistent=true\n";
    if (timer.randomDelaySeconds > 0) text += "RandomizedDelaySec=" + std::to_string(timer.randomDelaySeconds) + "\n";
    return text + "\n[Install]\nWantedBy=timers.target\n";
}

std::string x::app::timer_service_text(const x::app::Timer& timer)
{
    std::string exec;

    if (timer.command.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "timer without command");
    for (const std::string& word: timer.command)
        exec += (exec.empty() ? "" : " ") + unit_word(word, true);
    return "[Unit]\nDescription=" + one_line(timer.description) + "\n\n[Service]\nType=oneshot\nExecStart=" + exec + "\n";
}

std::string x::app::desktop_entry(const std::string& name, const std::vector<std::string>& command, const std::string& description)
{
    std::string exec;

    if (command.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "entry without command");
    for (const std::string& word: command)
        exec += (exec.empty() ? "" : " ") + exec_word(word);
    return "[Desktop Entry]\nType=Application\nName=" + one_line(name) + "\nComment=" + one_line(description)
        + "\nExec=" + exec + "\nTerminal=false\n";
}

std::string x::app::launch_agent(const std::string& label, const std::vector<std::string>& command)
{
    if (command.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "agent without command");

    std::string text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        "<plist version=\"1.0\">\n<dict>\n\t<key>Label</key>\n\t<string>" + xml_text(label) + "</string>\n"
        "\t<key>ProgramArguments</key>\n\t<array>\n";

    for (const std::string& word: command)
        text += "\t\t<string>" + xml_text(word) + "</string>\n";
    return text + "\t</array>\n\t<key>RunAtLoad</key>\n\t<true/>\n</dict>\n</plist>\n";
}
