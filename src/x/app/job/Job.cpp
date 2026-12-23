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
##  @file Job.cpp

File Description:
##  Long work with a progress, cancelled and resumed
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/paths/files.hpp"
#include "x/app/job/Job.hpp"
#include <system_error>
#include <exception>
#include <format>

void x::app::JobControl::progress(const std::uint64_t done, const std::uint64_t total, std::string_view step)
{
    {
        const std::lock_guard<std::mutex> guard(this->_job._lock);
        this->_job._status.done = done;
        this->_job._status.total = total;
        this->_job._status.step = step;
    }
    this->_job.tell_();
}

void x::app::JobControl::save(x::app::Value checkpoint)
{
    this->_job._checkpoint = std::move(checkpoint);
    if (!this->_job._file.empty())
        x::app::write_file(this->_job._file, this->_job._checkpoint.dump());
}

std::stop_token x::app::JobControl::token(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return this->_job._stop.get_token();
}

bool x::app::JobControl::cancelled(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return this->_job._stop.stop_requested();
}

const x::app::Value& x::app::JobControl::checkpoint(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return this->_job._checkpoint;
}

x::app::Job::Job(std::string name, x::app::JobWork work, std::filesystem::path checkpoint, x::app::JobListener listener)
: _name{std::move(name)}, _work{std::move(work)}, _file{std::move(checkpoint)}, _listener{std::move(listener)}
{
    if (!this->_work)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "job without work: " + this->_name);
    this->_status.name = this->_name;
}

x::app::Job::~Job()
{
    this->cancel();
}

void x::app::Job::claim_(void)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    if (this->_started)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "job already run: " + this->_name);
    this->_started = true;
}

void x::app::Job::run(void)
{
    this->claim_();
    this->execute_();
}

void x::app::Job::start(void)
{
    this->claim_();
    this->_thread = std::jthread([this](void) {this->execute_();});
}

void x::app::Job::cancel(void)
{
    (void)this->_stop.request_stop();
}

x::app::JobState x::app::Job::wait(void)
{
    if (this->_thread.joinable()) this->_thread.join();
    return this->status().state;
}

x::app::JobStatus x::app::Job::status(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return this->_status;
}

// The listener is outside of the lock: it may cancel the job or read its status
void x::app::Job::tell_(void) const
{
    if (this->_listener) this->_listener(this->status());
}

void x::app::Job::finish_(const x::app::JobState state, const std::string& error)
{
    std::error_code ignored;

    if (state == x::app::JobState::Done && !this->_file.empty())
        (void)std::filesystem::remove(this->_file, ignored);
    {
        const std::lock_guard<std::mutex> guard(this->_lock);
        this->_status.state = state;
        this->_status.error = error;
    }
    try {
        this->tell_();
    } catch (const std::exception&) {} // the job is over: nothing left to fail
}

// A stopped work ends Cancelled, whatever it did of the request: its checkpoint is kept
void x::app::Job::execute_(void)
{
    if (this->_stop.stop_requested()) {
        this->finish_(x::app::JobState::Cancelled, "");
        return;
    }
    try {
        if (!this->_file.empty()) {
            const std::optional<std::string> saved = x::app::read_file(this->_file);
            x::app::Value value = x::app::Value::parse(saved.value_or("null"), nullptr, false);
            if (!value.is_discarded()) this->_checkpoint = std::move(value); // else: from the beginning
        }
        {
            const std::lock_guard<std::mutex> guard(this->_lock);
            this->_status.state = x::app::JobState::Running;
        }
        this->tell_();

        x::app::JobControl control(*this);
        this->_work(control);
        this->finish_(this->_stop.stop_requested() ? x::app::JobState::Cancelled : x::app::JobState::Done, "");
    } catch (const std::exception& e) {
        const bool stopped = this->_stop.stop_requested(); // a work may throw to stop
        this->finish_(stopped ? x::app::JobState::Cancelled : x::app::JobState::Failed, stopped ? "" : e.what());
    } catch (...) {
        this->finish_(x::app::JobState::Failed, "unknown error");
    }
}

std::string_view x::app::job_state_name(const x::app::JobState state)
{
    switch (state) {
        case x::app::JobState::Waiting: return "waiting";
        case x::app::JobState::Running: return "running";
        case x::app::JobState::Done:    return "done";
        case x::app::JobState::Failed:  return "failed";
        default:                        return "cancelled";
    }
}

std::string x::app::job_text(const x::app::JobStatus& status)
{
    std::string text = std::format("{}: {}", status.name, x::app::job_state_name(status.state));

    if (status.total != 0)
        text += std::format(" {}%", static_cast<int>(100.0 * static_cast<double>(status.done) / static_cast<double>(status.total)));
    if (!status.error.empty())
        text += " (" + status.error + ")";
    else if (!status.step.empty() && status.state != x::app::JobState::Done)
        text += " " + status.step;
    return text;
}

x::app::Value x::app::job_json(const x::app::JobStatus& status)
{
    return {
        {"name", status.name},
        {"state", x::app::job_state_name(status.state)},
        {"done", status.done},
        {"total", status.total},
        {"step", status.step},
        {"error", status.error},
    };
}
