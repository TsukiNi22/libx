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
##  @file InstanceLock.cpp

File Description:
##  One instance of a program at a time
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/InstanceLock.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include <charconv>

x::app::InstanceLock::InstanceLock(std::filesystem::path file)
: _file{std::move(file)}
{
    /* Nothing */
}

x::app::InstanceLock::~InstanceLock()
{
    this->unlock();
}

bool x::app::InstanceLock::tryLock(void)
{
    if (this->locked()) return true;
    if (this->_file.has_parent_path()) x::app::make_private_folder(this->_file.parent_path());

    // Lines of QLockFile: process id, application, host
    const std::string content = std::to_string(x::app::process_id()) + "\n"
        + x::app::platform::executable().filename().string() + "\n"
        + x::app::host_name() + "\n";

    this->_handle = x::app::platform::lock_file(this->_file, content);
    return this->locked();
}

void x::app::InstanceLock::unlock(void)
{
    if (!this->locked()) return;
    x::app::platform::unlock_file(this->_handle);
    this->_handle = -1;
    // The file stays: removing it would let two processes lock two files of the same name
}

std::optional<long long> x::app::InstanceLock::owner(void) const
{
    const std::optional<std::string> content = x::app::read_file(this->_file, 4096);
    long long pid = 0;

    if (!content.has_value()) return std::nullopt;
    if (std::from_chars(content->data(), content->data() + content->size(), pid).ec != std::errc{}) return std::nullopt;
    return pid;
}
