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
##  @file JobProbe.cpp

File Description:
##  Listener of a job in a test
\**************************************************************/

#include <utils/utils.hpp>
#include "x/testkit/JobProbe.hpp"

void x::testkit::JobProbe::cancel_at(x::app::Job& job, const std::uint64_t done)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_job = &job;
    this->_limit = done;
}

void x::testkit::JobProbe::record_(const x::app::JobStatus& status)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    this->_seen.push_back(status);
    if (this->_job != nullptr && this->_limit.has_value() && status.done >= *this->_limit)
        this->_job->cancel();
}

x::app::JobListener x::testkit::JobProbe::listener(void) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return [this](const x::app::JobStatus& status) {this->record_(status);};
}

std::vector<x::app::JobStatus> x::testkit::JobProbe::seen(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return this->_seen;
}
