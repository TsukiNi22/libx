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
#include "x/app/doctor/Doctor.hpp"
#include <filesystem>
#include <algorithm>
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
    utils::encapsulation::Process process;
    utils::encapsulation::Pipe output;
    int code = -1;
    bool waited = false;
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

_nodiscard static utils::encapsulation::Pipe new_pipe(void)
{
    int fds[2] = {-1, -1};

    if (utils::platform::pipe(fds) != 0) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No pipe");} // xstyle: ignore LU-SYSCALL - needs O_CLOEXEC / O_NONBLOCK at creation
    x::app::platform::close_on_exec(fds[0]);
    x::app::platform::close_on_exec(fds[1]);
    return utils::encapsulation::Pipe(fds[0], fds[1]);
}

// The standard input holding `input`: a file in memory where the system has one, else a pipe
_nodiscard static utils::encapsulation::Pipe input_of(const std::string& program, std::string_view input)
{
    if (!input.empty()) {
        const int file = x::app::platform::memory_input(input);
        if (file >= 0) return utils::encapsulation::Pipe(file, -1);
    }
    if (input.size() > X_COMMAND_INPUT_LIMIT) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Input of a program over 4096 bytes");

    utils::encapsulation::Pipe in = new_pipe();
    // Written first, then closed: the program reads it and reaches the end
    if (!input.empty() && utils::platform::write(in.getWrite(), input.data(), input.size()) != static_cast<long>(input.size())) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Input of " + program);
    }
    in.closeWrite();
    return in;
}

bool x::app::Command::read(std::string& into, const std::chrono::milliseconds wait)
{
    if (!this->_impl || this->_impl->output.getRead() < 0) return false;

    std::array<char, 4096> buffer;
    std::chrono::milliseconds timeout = wait;
    // What is there now, waiting for the first bytes only. Bounded: a chatty program doesn't hold the caller
    for (int reads = 0; reads < 256; ++reads) {
        if (!x::app::platform::readable(this->_impl->output.getRead(), timeout)) return true;

        const ssize_t size = utils::platform::read(this->_impl->output.getRead(), buffer.data(), buffer.size());
        if (size <= 0) {
            this->_impl->output.close();
            return false;
        }
        into.append(buffer.data(), static_cast<std::size_t>(size));
        timeout = std::chrono::milliseconds(0);
    }
    return true;
}

bool x::app::Command::running(void)
{
    if (!this->_impl || this->_impl->waited) return false;
    return !x::app::platform::has_exited(this->_impl->process.getPid());
}

int x::app::Command::wait(void)
{
    if (!this->_impl || this->_impl->waited) return this->_impl ? this->_impl->code : -1;

    const utils::encapsulation::Status status = this->_impl->process.wait();
    this->_impl->code = status.exited ? status.code : -1;
    this->_impl->waited = true;
    return this->_impl->code;
}

void x::app::Command::kill(void)
{
    if (!this->_impl || this->_impl->waited) return;
    this->_impl->process.kill(); // waits for the end too: no zombie left
    this->_impl->waited = true;
    this->_impl->code = -1;
}

x::app::Command& x::app::Command::operator=(Command&& other) noexcept
{
    if (this == &other) return *this;
    try {this->kill();} catch (...) {}
    this->_impl = std::move(other._impl);
    return *this;
}

x::app::Command::Command(const std::string& program, const std::vector<std::string>& args, const x::app::CommandOptions& options)
: _impl{std::make_unique<Impl>()}
{
    const std::string path = program_path(program);
    const utils::encapsulation::Pipe in = input_of(program, options.input);
    const bool dropped = !options.capture || options.errors == x::app::ErrorOutput::Dropped;
    const utils::encapsulation::Pipe null = utils::encapsulation::Pipe(dropped ? x::app::platform::null_output() : -1, -1);

    this->_impl->process.dup(in.getRead(), 0);
    if (options.capture) {
        this->_impl->output = new_pipe();
        this->_impl->process.dup(this->_impl->output.getWrite(), 1);
    } else {
        this->_impl->process.dup(null.getRead(), 1);
    }
    if (options.errors == x::app::ErrorOutput::Merged)
        this->_impl->process.dup(options.capture ? this->_impl->output.getWrite() : null.getRead(), 2);
    else if (options.errors == x::app::ErrorOutput::Dropped)
        this->_impl->process.dup(null.getRead(), 2);
    (void)this->_impl->process.spawn(path, args);
    if (options.capture) this->_impl->output.closeWrite(); // only the program writes: its exit ends the output
}

x::app::Command::Command(Command&& other) noexcept = default;

x::app::Command::~Command()
{
    try {this->kill();} catch (...) {}
}

_nodiscard x::app::CommandResult x::app::run_command(const std::string& program, const std::vector<std::string>& args, const x::app::CommandOptions& options)
{
    x::app::CommandResult result;

    try {
        x::app::Command command(program, args, options);
        const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + options.timeout;
        std::string chunk;
        bool open = options.capture;

        // The output can be closed before the end of the program: both are waited for
        while (open || command.running()) {
            const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
            if (left.count() <= 0) {
                command.kill();
                result.timedOut = true;
                return result;
            }
            if (open) open = command.read(chunk, std::min(left, std::chrono::milliseconds(100)));
            else std::this_thread::sleep_for(std::chrono::milliseconds(2));
            if (chunk.size() > options.limit - result.output.size()) result.truncated = true;
            result.output.append(chunk, 0, std::min(chunk.size(), options.limit - result.output.size()));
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
    const std::string extension = path.extension().string();

    // Windows runs them through cmd.exe, which reads the arguments as commands
    if (extension == ".bat" || extension == ".cmd" || extension == ".BAT" || extension == ".CMD")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "A script of cmd.exe is not started: " + program);
    return x::app::platform::detach(path.string(), args, options);
}

int x::app::run_attached(const std::string& program, const std::vector<std::string>& args)
{
    const std::string path = program_path(program);
    const InterruptsHeld held;
    utils::encapsulation::Process process;

    (void)process.spawn(path, args);
    const utils::encapsulation::Status status = process.wait();
    if (status.exited) return status.code;
    return status.sig > 0 ? 128 + status.sig : -1;
}
