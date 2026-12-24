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
##  @file worker.cpp

File Description:
##  A thread of its own for what belongs to one: COM, a desktop
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/worker.hpp"

//----------------------------------------------------------------//
/* FUNCTION */

void x::desktop::Worker::loop_(std::stop_token stop, const std::function<void(void)>& begin, const std::function<void(void)>& end)
{
    if (begin) begin();
    while (true) {
        std::packaged_task<void()> task;
        {
            std::unique_lock guard(this->_lock);
            if (!this->_wake.wait(guard, stop, [this](void) {return !this->_tasks.empty();})) break;
            task = std::move(this->_tasks.front());
            this->_tasks.pop_front();
        }
        task();
    }
    if (end) end();
}

void x::desktop::Worker::run(std::function<void(void)> task)
{
    std::packaged_task<void()> packaged(std::move(task));
    std::future<void> done = packaged.get_future();
    {
        const std::scoped_lock guard(this->_lock);
        this->_tasks.push_back(std::move(packaged));
    }
    this->_wake.notify_one();
    done.get();
}

x::desktop::Worker::Worker(std::function<void(void)> begin, std::function<void(void)> end)
{
    this->_thread = std::jthread([this, begin = std::move(begin), end = std::move(end)](std::stop_token stop) {this->loop_(stop, begin, end);});
}
