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
##  @file encode.cpp

File Description:
##  Unit tests of encode
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/vt/encode.hpp>
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- encode_key ------------------------------- */

TEST(encode_key, Characters)
{
    const x::term::Modes modes;

    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Char, U'é'}, modes), "é");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Char, U'c', 0, true}, modes), "\x03");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Char, U'x', 0, false, true}, modes), "\x1bx");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Char, U' ', 0, true}, modes), std::string(1, '\0'));
}

TEST(encode_key, SpecialKeys)
{
    x::term::Modes modes;

    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Up}, modes), "\x1b[A");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Up, 0, 0, true}, modes), "\x1b[1;5A");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Delete, 0, 0, false, false, true}, modes), "\x1b[3;2~");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Function, 0, 1}, modes), "\x1bOP");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Function, 0, 5}, modes), "\x1b[15~");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Function, 0, 13}, modes), "");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Enter}, modes), "\r");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Tab, 0, 0, false, false, true}, modes), "\x1b[Z");
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Backspace}, modes), "\x7f");
    EXPECT_EQ(x::term::encode_key({}, modes), "");
    modes.application_cursor = true;
    EXPECT_EQ(x::term::encode_key({x::term::KeyCode::Up}, modes), "\x1bOA");
}

/* ------------------------------- encode_mouse ------------------------------- */

TEST(encode_mouse, OnlyWhenAsked)
{
    x::term::Modes modes;
    x::term::Mouse mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {2, 3}};

    EXPECT_EQ(x::term::encode_mouse(mouse, modes), "");
    modes.mouse_click = true;
    EXPECT_EQ(x::term::encode_mouse(mouse, modes), "\x1b[M #$");
    modes.mouse_sgr = true;
    EXPECT_EQ(x::term::encode_mouse(mouse, modes), "\x1b[<0;3;4M");
    mouse.action = x::term::MouseAction::Release;
    EXPECT_EQ(x::term::encode_mouse(mouse, modes), "\x1b[<0;3;4m");
    mouse.action = x::term::MouseAction::Move;
    EXPECT_EQ(x::term::encode_mouse(mouse, modes), "");
    modes.mouse_drag = true;
    EXPECT_EQ(x::term::encode_mouse(mouse, modes), "\x1b[<32;3;4M");
    EXPECT_EQ(x::term::encode_mouse({x::term::MouseButton::WheelUp, x::term::MouseAction::Press, {0, 0}}, modes), "\x1b[<64;1;1M");
}

TEST(encode_mouse, OutOfRange)
{
    x::term::Modes modes;

    modes.mouse_click = true;
    EXPECT_EQ(x::term::encode_mouse({x::term::MouseButton::Left, x::term::MouseAction::Press, {300, 0}}, modes), "");
    EXPECT_EQ(x::term::encode_mouse({x::term::MouseButton::Left, x::term::MouseAction::Press, {-1, 0}}, modes), "");
}

/* ------------------------------- encode_paste ------------------------------- */

TEST(encode_paste, LinesAndControls)
{
    x::term::Modes modes;

    EXPECT_EQ(x::term::encode_paste("a\r\nb\nc", modes), "a\rb\rc");
    modes.bracketed_paste = true;
    EXPECT_EQ(x::term::encode_paste("a\x1b[201~\tb", modes), "\x1b[200~a[201~\tb\x1b[201~");
}
