/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Command.cpp

File Description:
##  Program run without a shell, its output read, bounded in time and size
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/app/process/Command.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/platform/child.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/process/list.hpp"
#include <filesystem>
#include <algorithm>
#include <optional>
#include <cctype>
#include <thread>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
#define X_COMMAND_INPUT_LIMIT 4096 // fits in the buffer of a pipe: written before the program runs

// The interrupts go to the program run while it lives
struct InterruptsHeld {
    InterruptsHeld(void) {x::app::platform::hold_interrupts(true);};
    ~InterruptsHeld()    {x::app::platform::hold_interrupts(false);};
};

struct x::app::Command::Impl {
    x::app::platform::Child child;
    utils::encapsulation::Pipe output;
    utils::encapsulation::Pipe channel; // ours, CommandOptions::channel
    int code = -1;
    bool waited = false;

    ~Impl() {x::app::platform::release_child(this->child);};
};

//----------------------------------------------------------------//
/* FUNCTION */

_nodiscard static std::string program_path(const std::string& program)
{
    if (program.find_first_of("/\\") != std::string::npos) {
        if (std::filesystem::exists(program)) return program;
    } else {
        const std::optional<std::filesystem::path> found = x::app::find_program(program);
        if (found) return found->string();
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "Program not found: " + program);
}

utils::encapsulation::Pipe x::app::platform::new_pipe(void)
{
    int fds[2] = {-1, -1};

    if (utils::platform::pipe(fds) != 0) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No pipe");} // xstyle: ignore LU-SYSCALL - needs O_CLOEXEC / O_NONBLOCK at creation
    x::app::platform::close_on_exec(fds[0]);
    x::app::platform::close_on_exec(fds[1]);
    return utils::encapsulation::Pipe(fds[0], fds[1]);
}

// Windows drops the dots and spaces at the end of a name, and has no case
bool x::app::platform::cmd_script(std::string_view program)
{
    while (!program.empty() && (program.back() == '.' || program.back() == ' '))
        program.remove_suffix(1);
    if (program.size() < 4) return false;

    std::string end(program.substr(program.size() - 4));
    std::ranges::transform(end, end.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
    return end == ".bat" || end == ".cmd";
}

// The standard input holding `input`: a file in memory where the system has one, else a pipe
_nodiscard static utils::encapsulation::Pipe input_of(const std::string& program, std::string_view input)
{
    if (!input.empty()) {
        const int file = x::app::platform::memory_input(input);
        if (file >= 0) return utils::encapsulation::Pipe(file, -1);
    }
    if (input.size() > X_COMMAND_INPUT_LIMIT) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Input of a program over 4096 bytes");

    utils::encapsulation::Pipe in = x::app::platform::new_pipe();
    // Written first, then closed: the program reads it and reaches the end
    if (!input.empty() && utils::platform::write(in.getWrite(), input.data(), input.size()) != static_cast<long>(input.size())) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Input of " + program);
    }
    in.closeWrite();
    return in;
}

// What is there now on a pipe, waiting for its first bytes only; false: closed (its read end then)
_nodiscard static bool drain(utils::encapsulation::Pipe& from, std::string& into, std::chrono::milliseconds timeout)
{
    if (from.getRead() < 0) return false;

    std::array<char, 4096> buffer;
    // Bounded: a chatty program doesn't hold the caller
    for (int reads = 0; reads < 256; ++reads) {
        if (!x::app::platform::readable(from.getRead(), timeout)) return true;

        const ssize_t size = utils::platform::read(from.getRead(), buffer.data(), buffer.size());
        if (size <= 0) {
            from.closeRead(); // the write end may be in use by another thread
            return false;
        }
        into.append(buffer.data(), static_cast<std::size_t>(size));
        timeout = std::chrono::milliseconds(0);
    }
    return true;
}

bool x::app::Command::read(std::string& into, const std::chrono::milliseconds wait) // xstyle: ignore CPP-SINGLE-STATEMENT (pimpl: Impl is private to this file)
{
    return this->_impl && drain(this->_impl->output, into, wait);
}

bool x::app::Command::send(std::string_view bytes)
{
    if (!this->_impl || this->_impl->channel.getWrite() < 0) return false;
    return x::app::platform::channel_write(this->_impl->channel.getWrite(), bytes);
}

bool x::app::Command::receive(std::string& into, const std::chrono::milliseconds wait) // xstyle: ignore CPP-SINGLE-STATEMENT (pimpl: Impl is private to this file)
{
    return this->_impl && drain(this->_impl->channel, into, wait);
}

bool x::app::Command::running(void)
{
    if (!this->_impl || this->_impl->waited) return false;
    return !x::app::platform::has_exited(this->_impl->child.pid);
}

long long x::app::Command::pid(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (pimpl: Impl is private to this file)
{
    return this->_impl ? this->_impl->child.pid : -1;
}

int x::app::Command::wait(void)
{
    if (!this->_impl || this->_impl->waited) return this->_impl ? this->_impl->code : -1;

    const utils::encapsulation::Status status = x::app::platform::wait_child(this->_impl->child);
    this->_impl->code = status.exited ? status.code : -1;
    this->_impl->waited = true;
    return this->_impl->code;
}

void x::app::Command::kill(void)
{
    if (!this->_impl || this->_impl->waited) return;
    x::app::platform::kill_child(this->_impl->child); // waits for the end too: no zombie left
    this->_impl->waited = true;
    this->_impl->code = -1;
}

void x::app::Command::killTree(void)
{
    if (!this->_impl) return;
    if (this->_impl->waited) {
        (void)x::app::platform::order_group(this->_impl->child, x::app::platform::Order::Kill); // what it left
        return;
    }

    // Listed first: once a parent ends, its children are given to another
    const std::vector<x::app::ProcessInfo> found = x::app::process_tree(this->_impl->child.pid);

    (void)x::app::platform::order_group(this->_impl->child, x::app::platform::Order::Kill);
    for (const x::app::ProcessInfo& process: found)
        if (process.pid != this->_impl->child.pid) (void)x::app::platform::order_process(process.pid, x::app::platform::Order::Kill);
    this->kill();
}

bool x::app::Command::pause(void)
{
    if (!this->_impl || this->_impl->waited) return false;
    if (!x::app::platform::order_group(this->_impl->child, x::app::platform::Order::Pause))
        return x::app::platform::order_process(this->_impl->child.pid, x::app::platform::Order::Pause);
    (void)x::app::pause_tree(this->_impl->child.pid); // those that left the group
    return true;
}

bool x::app::Command::resume(void)
{
    if (!this->_impl || this->_impl->waited) return false;
    if (!x::app::platform::order_group(this->_impl->child, x::app::platform::Order::Resume))
        return x::app::platform::order_process(this->_impl->child.pid, x::app::platform::Order::Resume);
    (void)x::app::resume_tree(this->_impl->child.pid);
    return true;
}

x::app::Command& x::app::Command::operator=(Command&& other) noexcept
{
    if (this == &other) return *this;
    try {
        if (this->_impl && this->_impl->child.tree && !this->_impl->waited) this->killTree();
        this->kill();
    } catch (...) {}
    this->_impl = std::move(other._impl);
    return *this;
}

x::app::Command::Command(const std::string& program, const std::vector<std::string>& args, const x::app::CommandOptions& options)
: _impl{std::make_unique<Impl>()}
{
    std::string path = program_path(program);
    // The folder asked for is entered before the program is run
    if (!options.folder.empty()) path = std::filesystem::absolute(path).string();

    const utils::encapsulation::Pipe in = input_of(program, options.input);
    const bool dropped = !options.capture || options.errors == x::app::ErrorOutput::Dropped;
    const utils::encapsulation::Pipe null = utils::encapsulation::Pipe(dropped ? x::app::platform::null_output() : -1, -1);
    std::array<int, 3> streams = {in.getRead(), null.getRead(), -1};

    if (options.capture) {
        this->_impl->output = x::app::platform::new_pipe();
        streams[1] = this->_impl->output.getWrite();
    }
    if (options.errors == x::app::ErrorOutput::Merged) streams[2] = streams[1];
    else if (options.errors == x::app::ErrorOutput::Dropped) streams[2] = null.getRead();
    x::app::platform::ChannelEnds channel;

    if (options.channel) channel = x::app::platform::new_channel();
    this->_impl->child = x::app::platform::start_child(path, args, streams, options,
        {channel.theirs.getRead(), channel.theirs.getWrite()});
    this->_impl->channel = std::move(channel.ours); // theirs closed here: the end of the program ends the channel
    if (options.capture) this->_impl->output.closeWrite(); // only the program writes: its exit ends the output
}

x::app::Command::Command(Command&& other) noexcept = default;

x::app::Command::~Command()
{
    try {
        if (this->_impl && this->_impl->child.tree && !this->_impl->waited) this->killTree();
        this->kill();
    } catch (...) {}
}

_nodiscard x::app::CommandResult x::app::run_command(const std::string& program, const std::vector<std::string>& args, const x::app::CommandOptions& options)
{
    x::app::CommandResult result;

    try {
        x::app::Command command(program, args, options);
        const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + options.timeout;
        std::string chunk;
        std::optional<std::chrono::steady_clock::time_point> ended;
        bool open = options.capture;

        // The output can be closed before the end of the program: both are waited for
        while (open || command.running()) {
            if (!ended && !command.running()) ended = std::chrono::steady_clock::now();
            const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
            if (left.count() <= 0) {
                if (options.tree || options.memoryMax > 0 || options.cpuShare > 0) command.killTree();
                else command.kill();
                result.timedOut = true;
                return result;
            }
            if (open) open = command.read(chunk, std::min(left, std::chrono::milliseconds(100)));
            else std::this_thread::sleep_for(std::chrono::milliseconds(2));
            if (chunk.size() > options.limit - result.output.size()) result.truncated = true;
            result.output.append(chunk, 0, std::min(chunk.size(), options.limit - result.output.size()));
            // A grandchild may keep the pipe after the program (a service an installer starts): not waited for
            if (ended && (chunk.empty() || std::chrono::steady_clock::now() - *ended > std::chrono::seconds(1))) break;
            chunk.clear();
        }
        result.code = command.wait();
    } catch (const utils::exception::IException&) {
        result.code = -1;
    }
    return result;
}

long long x::app::start_detached(const std::string& program, const std::vector<std::string>& args, const x::app::DetachedOptions& options)
{
    // Absolute: the folder asked for is entered before the program is run
    const std::filesystem::path path = std::filesystem::absolute(program_path(program));
    // Windows runs them through cmd.exe, which reads the arguments as commands
    if (x::app::platform::cmd_script(path.string()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "A script of cmd.exe is not started: " + program);
    return x::app::platform::detach(path.string(), args, options);
}

int x::app::run_attached(const std::string& program, const std::vector<std::string>& args)
{
    const std::string path = program_path(program);
    const InterruptsHeld held;
    x::app::platform::Child child = x::app::platform::start_child(path, args, {-1, -1, -1}, {});
    const utils::encapsulation::Status status = x::app::platform::wait_child(child);

    x::app::platform::release_child(child);
    if (status.exited) return status.code;
    return status.sig > 0 ? 128 + status.sig : -1;
}
