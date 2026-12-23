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
##  @file Browser.cpp

File Description:
##  Life of the browser, then what a user does in the page
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/TcpChannel.hpp"
#include "x/testkit/web/Browser.hpp"
#include "x/testkit/web/process.hpp"
#include "x/testkit/web/keys.hpp"
#include <x/app/doctor/Doctor.hpp>
#include <thread>

//----------------------------------------------------------------//
/* DEFINE */
static constexpr std::string_view ELEMENT = "element-6066-11e4-a52e-4f735466cecf"; // key of an element id in WebDriver
static constexpr std::chrono::milliseconds STEP{20}; // between two looks

// The port, once the Firefox just started listens
static std::uint16_t wait_port(x::testkit::BrowserProcess& browser, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (browser.process.running() && std::chrono::steady_clock::now() < end) {
        const std::uint16_t port = browser.profile.port();
        if (port != 0) return port;
        std::this_thread::sleep_for(STEP);
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::Process,
        browser.process.running() ? "Browser: Firefox does not listen" : "Browser: Firefox stopped at its start");
}

x::testkit::Browser::Browser(const x::testkit::BrowserOptions& options)
{
    const std::filesystem::path program = options.program.empty() ? x::app::find_program("firefox").value_or("firefox") : options.program;

    this->_process = std::make_unique<x::testkit::BrowserProcess>(options, program);
    this->_marionette = std::make_unique<x::testkit::Marionette>(
        std::make_unique<x::testkit::TcpChannel>(wait_port(*this->_process, options.timeout)), options.timeout);
    (void)this->_marionette->call("WebDriver:NewSession");
    (void)this->_marionette->call("WebDriver:SetWindowRect", {{"width", options.width}, {"height", options.height}});
}

x::testkit::Browser::Browser(std::unique_ptr<x::testkit::IChannel> channel)
: _marionette{std::make_unique<x::testkit::Marionette>(std::move(channel))}
{
    (void)this->_marionette->call("WebDriver:NewSession");
}

x::testkit::Browser::~Browser()
{
    // The browser is ended below whatever it answers
    try {
        if (this->_marionette)
            (void)this->_marionette->call(this->_process ? "Marionette:Quit" : "WebDriver:DeleteSession",
                this->_process ? x::app::Value{{"flags", {"eForceQuit"}}} : x::app::Value::object());
    } catch (...) {
        // Already gone
    }
    this->_marionette.reset();
    this->_process.reset();
}

std::string x::testkit::Browser::element_(std::string_view selector)
{
    try {
        const x::app::Value found = this->_marionette->call("WebDriver:FindElement", {{"using", "css selector"}, {"value", selector}});
        return found.at("value").at(std::string(ELEMENT)).get<std::string>();
    } catch (const utils::exception::IException& e) {
        if (e.getCode() != utils::exception::InternalCode::InvalidAction) throw;
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownKey, "Browser: no element: " + std::string(selector));
    }
}

void x::testkit::Browser::click(std::string_view selector)
{
    (void)this->_marionette->call("WebDriver:ElementClick", {{"id", this->element_(selector)}});
}

void x::testkit::Browser::type(std::string_view selector, std::string_view text)
{
    (void)this->_marionette->call("WebDriver:ElementSendKeys", {{"id", this->element_(selector)}, {"text", text}});
}

void x::testkit::Browser::press(std::string_view keys)
{
    (void)this->_marionette->call("WebDriver:PerformActions", x::testkit::keys::actions(keys));
    (void)this->_marionette->call("WebDriver:ReleaseActions");
}
