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
##  @file command_line.cpp

File Description:
##  Command line of Windows
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/windows/command_line.hpp"
#include <string_view>
#include <filesystem>
#include <algorithm>
#include <cwctype>

static constexpr std::size_t SCRIPT_LINE_LIMIT = 8191; // of cmd.exe: a longer line is cut, its quotes with it

//----------------------------------------------------------------//
/* FUNCTION */

static std::wstring wide(const std::string& text)
{
    return std::filesystem::path(std::u8string(text.begin(), text.end())).wstring();
}

// CommandLineToArgvW: the backslashes before a quote are doubled
static void quote(std::wstring& line, const std::wstring& text)
{
    std::size_t slashes = 0;

    line += L'"';
    for (const wchar_t c: text) {
        if (c == L'\\') {++slashes; line += c; continue;}
        if (c == L'"') line.append(slashes + 1, L'\\');
        slashes = 0;
        line += c;
    }
    line.append(slashes, L'\\');
    line += L'"';
}

std::wstring x::app::platform::command_line(const std::vector<std::string>& words)
{
    std::wstring line;

    for (const std::string& word: words) {
        if (!line.empty()) line += L' ';
        quote(line, wide(word));
    }
    return line;
}

std::wstring x::app::platform::plain_line(const std::vector<std::string>& words)
{
    std::wstring line;

    for (const std::string& word: words) {
        if (!line.empty()) line += L' ';
        if (!word.empty() && word.find_first_of(" \t\n\v\"") == std::string::npos) line += wide(word);
        else quote(line, wide(word));
    }
    return line;
}

/*
 * One argument of a script. Inside quotes cmd.exe takes & | < > ^ ( ) as text; a quote is doubled, so they stay
 * balanced; "%" would be expanded even there: each is preceded by an expansion that gives nothing
*/
static void script_word(std::wstring& line, const std::wstring& text)
{
    static constexpr std::wstring_view bare = L"#$*+-./:?@\\_";
    const bool quoted = text.empty() || text.back() == L'\\'
        || std::ranges::any_of(text, [](const wchar_t c) {return !std::iswalnum(c) && bare.find(c) == std::wstring_view::npos;});
    std::size_t slashes = 0;

    if (quoted) line += L'"';
    for (const wchar_t c: text) {
        if (c < L' ' && c != L'\t')
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Control character in an argument of a script");
        if (c == L'\\') {++slashes; line += c; continue;}
        if (c == L'"') {
            line.append(slashes, L'\\');
            line += L'"';
        } else if (c == L'%') {
            line += L"%%cd:~,";
        }
        slashes = 0;
        line += c;
    }
    if (!quoted) return;
    line.append(slashes, L'\\');
    line += L'"';
}

std::wstring x::app::platform::script_line(const std::wstring& script, const std::vector<std::string>& args)
{
    // /d: no AutoRun of the registry, /e:ON: the expansion used for "%", /v:OFF: "!" stays text
    std::wstring line = L"cmd.exe /e:ON /v:OFF /d /c \"\"";

    if (script.find_first_of(L"\"%\r\n") != std::wstring::npos)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Script path cmd.exe cannot take");
    line += script + L"\"";
    for (const std::string& argument: args) {
        line += L' ';
        script_word(line, wide(argument));
    }
    line += L'"';
    if (line.size() > SCRIPT_LINE_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Line of a script over 8191 characters");
    return line;
}
