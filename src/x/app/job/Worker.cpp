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
##  @file Worker.cpp

File Description:
##  Tasks run in order on their own thread
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/job/Worker.hpp"
#include <exception>

//----------------------------------------------------------------//
/* FUNCTION */

void x::app::Worker::run_(const std::stop_token& stop)
{
    std::unique_lock<std::mutex> held(this->_lock);

    while (true) {
        this->_ready.wait(held, stop, [this](void) {return !this->_tasks.empty();});
        if (this->_tasks.empty()) break; // asked to stop, nothing left
        std::function<void(void)> task = std::move(this->_tasks.front());
        this->_tasks.pop_front();
        this->_busy = true;
        held.unlock();
        try {
            task();
        } catch (const std::exception& error) {
            if (this->_failed) this->_failed(error.what());
        }
        task = nullptr; // what it captured is destroyed out of the lock
        held.lock();
        this->_busy = false;
        if (this->_tasks.empty()) this->_idle.notify_all();
    }
}

void x::app::Worker::post(std::function<void(void)> task)
{
    {
        const std::lock_guard<std::mutex> held(this->_lock);
        this->_tasks.push_back(std::move(task));
    }
    this->_ready.notify_one();
}

void x::app::Worker::wait(void)
{
    std::unique_lock<std::mutex> held(this->_lock);

    this->_idle.wait(held, [this](void) {return this->_tasks.empty() && !this->_busy;});
}

x::app::Worker::Worker(std::function<void(const std::string&)> failed)
: _failed{std::move(failed)}, _thread{[this](const std::stop_token& stop) {this->run_(stop);}}
{
    /* Nothing */
}
