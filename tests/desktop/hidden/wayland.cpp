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
##  @file wayland.cpp

File Description:
##  Unit tests of the Wayland messages and keymaps
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/hidden/wayland.hpp"
#include <gtest/gtest.h>
#include <cstring>
#include <string>
#include <vector>

/* ------------------------------- Tools ------------------------------- */

static std::vector<std::uint8_t> bytes_of(const std::vector<std::uint32_t>& words)
{
    std::vector<std::uint8_t> bytes(words.size() * 4);

    std::memcpy(bytes.data(), words.data(), bytes.size());
    return bytes;
}

/* ------------------------------- Wire ------------------------------- */

TEST(WaylandWire, AMessageReadBack)
{
    x::desktop::WaylandMessage message(3, 2);
    message.add(7u).add("wl_seat");

    std::vector<std::uint8_t> received = bytes_of(message.words());
    const std::optional<x::desktop::WaylandEvent> event = x::desktop::take_event(received);

    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(event->object, 3u);
    EXPECT_EQ(event->opcode, 2u);
    ASSERT_FALSE(event->words.empty());
    EXPECT_EQ(event->words[0], 7u);
    std::size_t at = 1;
    EXPECT_EQ(x::desktop::wayland_string(event->words, at), "wl_seat");
    EXPECT_EQ(at, event->words.size());
    EXPECT_TRUE(received.empty());
}

TEST(WaylandWire, ACutMessageWaits)
{
    std::vector<std::uint8_t> received = bytes_of(x::desktop::WaylandMessage(1, 0).add(5u).words());
    received.pop_back();

    EXPECT_FALSE(x::desktop::take_event(received).has_value());
    EXPECT_EQ(received.size(), 11u);
}

/* ------------------------------- Keymaps ------------------------------- */

TEST(WaylandKeymap, OneKeyPerCharacter)
{
    const std::string keymap = x::desktop::character_keymap(U"é\n");

    EXPECT_NE(keymap.find("U00E9"), std::string::npos);
    EXPECT_NE(keymap.find("Return"), std::string::npos);
    EXPECT_NE(x::desktop::base_keymap().find("xkb_keymap"), std::string::npos);
}
