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
##  @file Service.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/service/Service.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>
#include <sys/wait.h>
#include <unistd.h>
#include <spawn.h>
#include <fcntl.h>
#include <cerrno>

// Run a program of the PATH, no shell, its output dropped. -1: not started
static int run(const std::string& program, const std::vector<std::string>& arguments)
{
    std::vector<char*> argv{const_cast<char*>(program.c_str())};
    posix_spawn_file_actions_t actions;
    pid_t child = 0;
    int status = 0;

    for (const std::string& argument: arguments)
        argv.push_back(const_cast<char*>(argument.c_str())); // posix_spawn doesn't write them
    argv.push_back(nullptr);

    (void)::posix_spawn_file_actions_init(&actions);
    (void)::posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    (void)::posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);

    const int started = ::posix_spawnp(&child, program.c_str(), &actions, nullptr, argv.data(), ::environ);

    (void)::posix_spawn_file_actions_destroy(&actions);
    if (started != 0) return -1;
    while (::waitpid(child, &status, 0) < 0)
        if (errno != EINTR) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

x::app::Service::Service(std::string name, std::string systemctl)
: _name{std::move(name)}, _systemctl{std::move(systemctl)}
{
    x::app::check_name(this->_name);
}

std::filesystem::path x::app::Service::file(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return x::app::platform::system_folder(x::app::platform::Folder::Config, "systemd") / "user" / (this->_name + ".service");
}

bool x::app::Service::installed(void) const
{
    std::error_code error;

    return std::filesystem::exists(this->file(), error);
}

void x::app::Service::install(const x::app::Unit& unit) const
{
    x::app::write_file(this->file(), x::app::unit_text(unit), x::app::Access::Shared);
    (void)run(this->_systemctl, {"--user", "daemon-reload"});
}

void x::app::Service::remove(void) const
{
    std::error_code error;

    if (!this->installed()) return;
    (void)run(this->_systemctl, {"--user", "disable", "--now", this->_name + ".service"});
    if (!std::filesystem::remove(this->file(), error) || error)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, this->file().string() + ": " + error.message());
    (void)run(this->_systemctl, {"--user", "daemon-reload"});
}

bool x::app::Service::control(std::string_view verb) const
{
    if (verb != "start" && verb != "stop" && verb != "restart" && verb != "enable" && verb != "disable")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "service verb: " + std::string(verb));
    return run(this->_systemctl, {"--user", std::string(verb), this->_name + ".service"}) == 0;
}

bool x::app::Service::active(void) const
{
    return run(this->_systemctl, {"--user", "is-active", "--quiet", this->_name + ".service"}) == 0;
}
