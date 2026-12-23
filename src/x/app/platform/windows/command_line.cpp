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
#include <utils/utils.hpp>
#include "x/app/platform/windows/command_line.hpp"
#include <filesystem>

std::wstring x::app::platform::command_line(const std::vector<std::string>& words)
{
    std::wstring line;

    for (const std::string& word: words) {
        const std::wstring text = std::filesystem::path(std::u8string(word.begin(), word.end())).wstring();
        std::size_t slashes = 0;

        line += line.empty() ? L"\"" : L" \"";
        for (const wchar_t c: text) {
            if (c == L'\\') {++slashes; line += c; continue;}
            if (c == L'"') line.append(slashes + 1, L'\\'); // the backslashes before a quote are doubled
            slashes = 0;
            line += c;
        }
        line.append(slashes, L'\\');
        line += L'"';
    }
    return line;
}
