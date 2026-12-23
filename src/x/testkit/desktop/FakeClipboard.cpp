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
##  @file FakeClipboard.cpp

File Description:
##  Clipboard in memory
\**************************************************************/

#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeClipboard.hpp"
#include <utility>

//----------------------------------------------------------------//
/* DEFINE */
#define FAKE_LIMIT (1024 * 1024) // bytes of a text, the default of ClipboardOptions

//----------------------------------------------------------------//
/* FUNCTION */

void x::testkit::FakeClipboard::copy(const std::map<std::string, std::string>& formats)
{
    this->_data.clear();
    this->_data.insert(formats.begin(), formats.end());

    const auto it = this->_data.find(X_CLIPBOARD_TEXT);
    if (this->_changed && it != this->_data.end() && !it->second.empty() && it->second.size() <= FAKE_LIMIT)
        this->_changed(it->second);
}

std::vector<std::string> x::testkit::FakeClipboard::types(void)
{
    std::vector<std::string> types;

    for (const auto &[type, _]: this->_data)
        types.push_back(type);
    return types;
}

x::desktop::Clip x::testkit::FakeClipboard::read(std::string_view type, const std::size_t limit)
{
    const auto it = this->_data.find(type);

    if (it == this->_data.end()) return {x::desktop::ClipStatus::Missing, ""};
    if (it->second.size() > limit) return {x::desktop::ClipStatus::TooBig, ""};
    return {x::desktop::ClipStatus::Ok, it->second};
}

bool x::testkit::FakeClipboard::write(std::string_view text)
{
    if (text.empty() || text.size() > FAKE_LIMIT) return false;
    this->_data.clear();
    this->_data.emplace(X_CLIPBOARD_TEXT, text);
    return true;
}

void x::testkit::FakeClipboard::watch(std::function<void(const std::string&)> changed) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    this->_changed = std::move(changed);
}
