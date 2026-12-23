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
##  @file process.cpp

File Description:
##  Firefox in its own process group, so that its content processes end with it
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/process.hpp"
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <spawn.h>
#include <fcntl.h>
#include <thread>
#include <cerrno>

static constexpr std::chrono::seconds GRACE{5}; // to end by itself before SIGKILL

x::testkit::ChildProcess::ChildProcess(const std::filesystem::path& program, const std::vector<std::string>& arguments)
{
    const std::string name = program.string();
    std::vector<char*> argv{const_cast<char*>(name.c_str())};
    posix_spawn_file_actions_t actions;
    posix_spawnattr_t attributes;
    pid_t child = 0;

    for (const std::string& argument: arguments)
        argv.push_back(const_cast<char*>(argument.c_str())); // posix_spawn doesn't write them
    argv.push_back(nullptr);

    (void)::posix_spawn_file_actions_init(&actions);
    (void)::posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
    (void)::posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
    (void)::posix_spawnattr_init(&attributes);
    (void)::posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP);
    (void)::posix_spawnattr_setpgroup(&attributes, 0);

    const int started = ::posix_spawnp(&child, name.c_str(), &actions, &attributes, argv.data(), ::environ);

    (void)::posix_spawnattr_destroy(&attributes);
    (void)::posix_spawn_file_actions_destroy(&actions);
    if (started != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "Browser: can not start: " + name);
    this->_program = child;
    this->_handle = child; // the group has the pid of its first process
}

bool x::testkit::ChildProcess::running(void)
{
    if (this->_program == 0) return false;
    if (::waitpid(static_cast<pid_t>(this->_program), nullptr, WNOHANG) == 0) return true;
    this->_program = 0;
    return false;
}

x::testkit::ChildProcess::~ChildProcess()
{
    const pid_t group = static_cast<pid_t>(this->_handle);
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + GRACE;

    // Only the group made above
    if (group <= 1) return;
    (void)::kill(-group, SIGTERM);
    while (this->running() && std::chrono::steady_clock::now() < end)
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    (void)::kill(-group, SIGKILL);
    if (this->_program != 0)
        while (::waitpid(static_cast<pid_t>(this->_program), nullptr, 0) < 0 && errno == EINTR);
}
