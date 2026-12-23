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
##  @file AuditLog.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/log/AuditLog.hpp"
#include "x/app/paths/files.hpp"
#include <algorithm>
#include <chrono>
#include <format>

static std::string day_of(const std::chrono::system_clock::time_point time)
{
    const std::tm local = x::app::platform::local_time(std::chrono::system_clock::to_time_t(time));

    return std::format("{:04}-{:02}-{:02}", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

static std::string_view name_of(const x::app::Level level)
{
    switch (level) {
        case x::app::Level::Info: return "info";
        case x::app::Level::Warn: return "warn";
        default:                  return "alert";
    }
}

x::app::AuditLog::AuditLog(std::filesystem::path folder, std::string prefix, const std::size_t keep)
: _folder{std::move(folder)}, _prefix{std::move(prefix)}, _keep{keep}
{
    x::app::make_private_folder(this->_folder);
}

std::filesystem::path x::app::AuditLog::file(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return this->_folder / (this->_prefix + "-" + day_of(std::chrono::system_clock::now()) + ".jsonl");
}

void x::app::AuditLog::setListener(std::function<void(const x::app::Value&)> listener)
{
    std::lock_guard lock(this->_lock);

    this->_listener = std::move(listener);
}

x::app::Value x::app::AuditLog::write(const x::app::Level level, std::string_view category, std::string_view session,
    std::string_view message, const x::app::Value& data)
{
    const std::chrono::system_clock::time_point now = std::chrono::system_clock::now();
    x::app::Value entry = data.is_object() ? data : x::app::Value::object();
    std::function<void(const x::app::Value&)> listener;

    entry["ts"] = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
    entry["level"] = name_of(level);
    entry["cat"] = category;
    entry["session"] = session;
    entry["msg"] = message;

    // Text received from the network may hold invalid UTF-8: replaced, never an error
    const std::string line = entry.dump(-1, ' ', false, x::app::Value::error_handler_t::replace);
    {
        std::lock_guard lock(this->_lock);
        const std::filesystem::path path = this->_folder / (this->_prefix + "-" + day_of(now) + ".jsonl");

        if (path != this->_open || !this->_stream.is_open()) {
            std::error_code error;
            this->_stream.close();
            this->_stream.clear();
            this->_stream.open(path, std::ios::app);
            this->_open = path;
            if (this->_stream.is_open())
                std::filesystem::permissions(path, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write, error);
        }
        if (this->_stream.is_open()) this->_stream << line << '\n' << std::flush;
        this->_recent.push_back(entry);
        while (this->_recent.size() > this->_keep) this->_recent.pop_front();
        listener = this->_listener;
    }
    if (listener) listener(entry);
    return entry;
}

std::vector<x::app::Value> x::app::AuditLog::recent(const std::size_t count) const
{
    std::lock_guard lock(this->_lock);
    const std::size_t size = std::min(count, this->_recent.size());

    return std::vector<x::app::Value>(this->_recent.end() - static_cast<std::ptrdiff_t>(size), this->_recent.end());
}
