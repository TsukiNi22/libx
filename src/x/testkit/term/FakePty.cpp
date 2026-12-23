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
##  @file FakePty.cpp

File Description:
##  Pseudo terminal in memory
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include <x/testkit/term/FakePty.hpp>
#include <algorithm>

void x::testkit::FakePty::start(const x::term::PtyOptions& options)
{
    const std::lock_guard lock(this->_mutex);

    if (this->_options) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "terminal already started");
    this->_options = options;
}

std::size_t x::testkit::FakePty::read(std::span<char> out, const std::chrono::milliseconds timeout)
{
    std::unique_lock<std::mutex> lock(this->_mutex);

    this->_changed.wait_for(lock, timeout, [this](void) {return !this->_output.empty() || this->_code.has_value();});
    if (this->_output.empty()) return this->_code ? x::term::IPty::CLOSED : 0;
    const std::size_t size = std::min(out.size(), this->_output.size());
    std::copy_n(this->_output.begin(), size, out.begin());
    this->_output.erase(0, size);
    return size;
}

void x::testkit::FakePty::write(std::string_view bytes)
{
    const std::lock_guard lock(this->_mutex);

    if (!this->_code) this->_written += bytes;
}

void x::testkit::FakePty::resize(const x::term::Size size)
{
    const std::lock_guard lock(this->_mutex);

    this->_sizes.push_back(size);
}

void x::testkit::FakePty::terminate(void)
{
    {
        const std::lock_guard lock(this->_mutex);
        this->_terminated = true;
        if (!this->_code) this->_code = 143;
    }
    this->_changed.notify_all();
}

std::optional<int> x::testkit::FakePty::exitCode(void)
{
    const std::lock_guard lock(this->_mutex);

    return this->_code;
}

long long x::testkit::FakePty::pid(void) const
{
    const std::lock_guard lock(this->_mutex);

    return this->_options ? 4242 : -1; // no process: any number does
}

void x::testkit::FakePty::produce(std::string_view bytes)
{
    {
        const std::lock_guard lock(this->_mutex);
        this->_output += bytes;
    }
    this->_changed.notify_all();
}

void x::testkit::FakePty::finish(const int code)
{
    {
        const std::lock_guard lock(this->_mutex);
        this->_code = code;
    }
    this->_changed.notify_all();
}

std::string x::testkit::FakePty::written(void) const
{
    const std::lock_guard lock(this->_mutex);

    return this->_written;
}

std::optional<x::term::PtyOptions> x::testkit::FakePty::options(void) const
{
    const std::lock_guard lock(this->_mutex);

    return this->_options;
}

std::vector<x::term::Size> x::testkit::FakePty::sizes(void) const
{
    const std::lock_guard lock(this->_mutex);

    return this->_sizes;
}

bool x::testkit::FakePty::terminated(void) const
{
    const std::lock_guard lock(this->_mutex);

    return this->_terminated;
}
