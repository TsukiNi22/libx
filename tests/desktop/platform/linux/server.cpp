/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file server.cpp

File Description:
##  Unit tests of the backends of an X server, against a real one (Xvfb): skipped without it
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/clipboard/backends.hpp"
#include "x/desktop/platform/linux/screen/backends.hpp"
#include "x/desktop/platform/linux/window/backends.hpp"
#include "x/desktop/platform/linux/input/backends.hpp"
#include "x/desktop/input/ICapture.hpp"
#include <gtest/gtest.h> // before the headers of Xlib, whose macros break it
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <X11/Xlib.h>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <string>
#include <vector>
#undef None // the macro of Xlib hides the names "None" of C++

namespace {

const x::desktop::Session SESSION{x::desktop::DisplayServer::X11, x::desktop::Compositor::Unknown, false, ""};

// The connection of the test, another one than the ones of the backends
class XServer: public ::testing::Test {
    protected:
        Display* _display = nullptr;

        void SetUp(void) override
        {
            if (std::getenv("DISPLAY") != nullptr) this->_display = XOpenDisplay(nullptr);
            if (this->_display == nullptr) GTEST_SKIP() << "no X server";
        }

        void TearDown(void) override
        {
            if (this->_display != nullptr) XCloseDisplay(this->_display);
        }

        // A window on the screen
        Window window(const std::string& title, const long events)
        {
            const Window made = XCreateSimpleWindow(this->_display, DefaultRootWindow(this->_display), 10, 20, 200, 100, 0, 0, 0);
            XEvent event = {};

            XStoreName(this->_display, made, title.c_str());
            XSelectInput(this->_display, made, events | StructureNotifyMask);
            XMapRaised(this->_display, made);
            while (event.type != MapNotify)
                XNextEvent(this->_display, &event);
            return made;
        }
};

/* ------------------------------- Libraries ------------------------------- */

// The libraries extending libX11 hook the close of a connection: unloading one first ends in a crash
TEST_F(XServer, BackendsCloseAsManyTimesAsAsked)
{
    for (int round = 0; round < 3; ++round) {
        std::string error;
        EXPECT_NE(x::desktop::create_xtest_injector({.screen = {0, 0}, .session = SESSION}, error), nullptr) << error;
        EXPECT_NE(x::desktop::create_capture(error, SESSION), nullptr) << error;
        EXPECT_NE(x::desktop::create_x11_clipboard({.session = SESSION}, error), nullptr) << error;
        EXPECT_NE(x::desktop::create_x11_camera({.session = SESSION}, error), nullptr) << error;
    }
}

/* ------------------------------- XTest ------------------------------- */

// Characters the layout of the server has, and others it has not: each arrives as itself
TEST_F(XServer, TextOutsideTheLayout)
{
    const Window target = this->window("typing", KeyPressMask);
    const std::vector<KeySym> expected = {'a', 0xE9, 0x010020AC, 0x01006F22, 0xE9, 'b'}; // a é € 漢 é b
    std::vector<KeySym> received;
    std::string error;

    XSetInputFocus(this->_display, target, RevertToParent, CurrentTime);
    XSync(this->_display, False);
    const std::unique_ptr<x::desktop::IInjector> injector = x::desktop::create_xtest_injector({.screen = {0, 0}, .session = SESSION}, error);
    ASSERT_NE(injector, nullptr) << error;
    injector->text("a\xC3\xA9\xE2\x82\xAC\xE6\xBC\xA2\xC3\xA9" "b");

    for (int wait = 0; wait < 300 && received.size() < expected.size(); ++wait) {
        while (XPending(this->_display) > 0) {
            XEvent event = {};
            char buffer[32] = {};
            KeySym symbol = 0;
            XNextEvent(this->_display, &event);
            if (event.type == MappingNotify) XRefreshKeyboardMapping(&event.xmapping);
            if (event.type != KeyPress) continue;
            (void)XLookupString(&event.xkey, buffer, sizeof(buffer), &symbol, nullptr);
            if (!IsModifierKey(symbol)) received.push_back(symbol);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    EXPECT_EQ(received, expected);
}

/* ------------------------------- Clipboard ------------------------------- */

// One byte, or more than a request of the server holds: read back exactly as written
TEST_F(XServer, LongTextComesBackWhole)
{
    std::string error;
    const std::unique_ptr<x::desktop::IClipboard> clipboard = x::desktop::create_x11_clipboard({.session = SESSION}, error);
    std::string text;

    ASSERT_NE(clipboard, nullptr) << error;
    while (text.size() < 900000)
        text += "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x8C\x99"; // a é € 🌙
    for (const std::string& written: {std::string("a"), text}) {
        ASSERT_TRUE(clipboard->write(written));
        const x::desktop::Clip clip = clipboard->read(X_CLIPBOARD_TEXT, 1024 * 1024);
        EXPECT_EQ(clip.status, x::desktop::ClipStatus::Ok);
        EXPECT_EQ(clip.data.size(), written.size());
        EXPECT_TRUE(clip.data == written); // not printed: too long
    }
    EXPECT_EQ(clipboard->read(X_CLIPBOARD_TEXT, 1000).status, x::desktop::ClipStatus::TooBig);
}

/* ------------------------------- Windows ------------------------------- */

// A window of another workspace, or minimized, is not mapped and still is a window
TEST_F(XServer, ListKeepsTheWindowsNotShown)
{
    const Window shown = this->window("shown", 0);
    const Window hidden = this->window("hidden", 0);
    const Window clients[2] = {shown, hidden};
    std::string error;

    XChangeProperty(this->_display, DefaultRootWindow(this->_display), XInternAtom(this->_display, "_NET_CLIENT_LIST", False),
        XA_WINDOW, 32, PropModeReplace, reinterpret_cast<const unsigned char*>(clients), 2);
    XUnmapWindow(this->_display, hidden);
    XSync(this->_display, False);

    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_x11_windows(error);
    ASSERT_NE(windows, nullptr) << error;
    const std::vector<x::desktop::WindowInfo> list = windows->list();
    ASSERT_EQ(list.size(), 2u);
    EXPECT_EQ(list[1].title, "hidden");
    EXPECT_TRUE(windows->info(hidden).has_value());

    // Its place on the screen shows something else: no picture of it
    const std::unique_ptr<x::desktop::ICamera> camera = x::desktop::create_x11_camera({.session = SESSION}, error);
    ASSERT_NE(camera, nullptr) << error;
    EXPECT_TRUE(camera->frameOf(shown, error).has_value()) << error;
    EXPECT_FALSE(camera->frameOf(hidden, error).has_value());
    EXPECT_EQ(error, "the window is not shown");
}

} // namespace
