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
##  @file TextLog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/log/TextLog.hpp"
#include <system_error>
#include <fstream>
#include <chrono>
#include <format>

x::app::TextLog::TextLog(std::filesystem::path file, const std::uintmax_t limit)
: _file{std::move(file)}, _limit{limit}
{
    std::error_code error;

    if (this->_file.has_parent_path()) (void)std::filesystem::create_directories(this->_file.parent_path(), error);
}

void x::app::TextLog::write(std::string_view text)
{
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    const std::tm local = x::app::platform::local_time(std::chrono::system_clock::to_time_t(now));
    const long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    const std::string line = std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}.{:03} {}\n", local.tm_year + 1900,
        local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec, ms, text);
    std::lock_guard lock(this->_lock);
    std::error_code error;
    const std::uintmax_t size = std::filesystem::file_size(this->_file, error);

    if (!error && size > 0 && size + line.size() > this->_limit) {
        std::filesystem::path old = this->_file;
        old += ".1";
        (void)std::filesystem::remove(old, error);
        std::filesystem::rename(this->_file, old, error);
    }

    const bool exists = std::filesystem::exists(this->_file, error);
    std::ofstream stream(this->_file, std::ios::app | std::ios::binary); // "\n" on every system

    if (!stream) return;
    if (!exists) std::filesystem::permissions(this->_file, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write, error);
    stream << line;
}
