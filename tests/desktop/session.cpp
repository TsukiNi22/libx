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
##  @file session.cpp

File Description:
##  Unit tests of the session detection
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/session.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <map>

static x::desktop::Session detect(const std::map<std::string, std::string>& variables)
{
    return x::desktop::detect_session([&](std::string_view name) -> std::optional<std::string> {
        auto it = variables.find(std::string(name));
        if (it == variables.end()) return std::nullopt;
        return it->second;
    });
}

/* ------------------------------- Session ------------------------------- */

TEST(Session, NothingIsNoDisplay)
{
    const x::desktop::Session session = detect({});

    EXPECT_EQ(session.display, x::desktop::DisplayServer::None);
    EXPECT_EQ(session.compositor, x::desktop::Compositor::Unknown);
    EXPECT_FALSE(session.xwayland);
    EXPECT_EQ(session.socket, "");
}

TEST(Session, X11)
{
    const x::desktop::Session session = detect({{"DISPLAY", ":0"}});

    EXPECT_EQ(session.display, x::desktop::DisplayServer::X11);
    EXPECT_FALSE(session.xwayland);
}

TEST(Session, WaylandWithXwayland)
{
    const x::desktop::Session session = detect({{"WAYLAND_DISPLAY", "wayland-0"}, {"DISPLAY", ":0"}, {"XDG_CURRENT_DESKTOP", "ubuntu:GNOME"}});

    EXPECT_EQ(session.display, x::desktop::DisplayServer::Wayland);
    EXPECT_EQ(session.compositor, x::desktop::Compositor::Gnome);
    EXPECT_TRUE(session.xwayland);
}

TEST(Session, SocketsBeforeTheDesktopName)
{
    const x::desktop::Session sway = detect({{"XDG_SESSION_TYPE", "wayland"}, {"SWAYSOCK", "/run/sway.sock"}, {"XDG_CURRENT_DESKTOP", "KDE"}});
    const x::desktop::Session hyprland = detect({{"WAYLAND_DISPLAY", "w"}, {"HYPRLAND_INSTANCE_SIGNATURE", "abc"}, {"XDG_RUNTIME_DIR", "/run/u"}});

    EXPECT_EQ(sway.compositor, x::desktop::Compositor::Sway);
    EXPECT_EQ(sway.socket, "/run/sway.sock");
    EXPECT_EQ(hyprland.compositor, x::desktop::Compositor::Hyprland);
    EXPECT_EQ(hyprland.socket, "/run/u/hypr/abc/.socket.sock");
}

TEST(Session, DesktopNameIsAWholeEntry)
{
    EXPECT_EQ(detect({{"WAYLAND_DISPLAY", "w"}, {"XDG_CURRENT_DESKTOP", "NOTKDE"}}).compositor, x::desktop::Compositor::Unknown);
    EXPECT_EQ(detect({{"WAYLAND_DISPLAY", "w"}, {"XDG_CURRENT_DESKTOP", "KDE"}}).compositor, x::desktop::Compositor::Kde);
}
