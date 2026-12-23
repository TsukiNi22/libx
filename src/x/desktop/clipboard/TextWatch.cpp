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
##  @file TextWatch.cpp

File Description:
##  Definition of the TextWatch's methods
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/clipboard/TextWatch.hpp"

//----------------------------------------------------------------//
/* FUNCTION */

void x::desktop::TextWatch::run_(std::stop_token stoken, const x::desktop::TextProbe probe, const std::function<void(const std::string&)> changed, const std::chrono::milliseconds period, const std::size_t limit)
{
    std::optional<std::string> last = probe(); // what is already there is not a change

    while (!stoken.stop_requested()) {
        {
            std::unique_lock<std::mutex> lock(this->_lock);
            (void)this->_wake.wait_for(lock, stoken, period, [](void) {return false;});
        }
        if (stoken.stop_requested()) break;

        std::optional<std::string> text = probe();
        if (!text || text == last) continue;
        last = std::move(text);
        {
            std::lock_guard<std::mutex> lock(this->_lock);
            if (this->_own == last) continue;
            this->_own.reset();
        }
        if (!last->empty() && last->size() <= limit) changed(*last);
    }
}

void x::desktop::TextWatch::start(x::desktop::TextProbe probe, std::function<void(const std::string&)> changed, const std::chrono::milliseconds period, const std::size_t limit)
{
    this->stop();
    if (!probe || !changed) return;
    this->_thread = std::jthread([this, probe = std::move(probe), changed = std::move(changed), period, limit](std::stop_token stoken) {
        this->run_(stoken, probe, changed, period, limit);
    });
}

void x::desktop::TextWatch::stop(void)
{
    if (!this->_thread.joinable()) return;
    (void)this->_thread.request_stop();
    if (this->_thread.get_id() != std::this_thread::get_id()) this->_thread.join();
}

void x::desktop::TextWatch::wrote(std::string_view text)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    this->_own = std::string(text);
}
