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
##  @file KeyParser.cpp

File Description:
##  Unit tests of KeyParser
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/input/KeyParser.hpp>
#include <gtest/gtest.h>
#include <string>

// Names of the keys given by one feed, "?" for what is no key
static std::string names_(x::term::KeyParser& parser, std::string_view bytes)
{
    std::string out;

    for (const x::term::Event& event: parser.feed(bytes)) {
        const x::term::Key* key = std::get_if<x::term::Key>(&event);

        out += (out.empty() ? "" : " ") + (key == nullptr ? std::string("?") : x::term::key_name(*key));
    }
    return out;
}

static std::string names_(std::string_view bytes)
{
    x::term::KeyParser parser;

    return names_(parser, bytes);
}

static x::term::Mouse mouse_(std::string_view bytes)
{
    x::term::KeyParser parser;
    const std::vector<x::term::Event> events = parser.feed(bytes);

    if (events.size() != 1 || !std::holds_alternative<x::term::Mouse>(events[0])) {
        ADD_FAILURE() << "Expected one mouse event";
        return {};
    }
    return std::get<x::term::Mouse>(events[0]);
}

/* ------------------------------- keys ------------------------------- */

TEST(KeyParser, Characters)
{
    EXPECT_EQ(names_("a é€"), "a space é €");
    EXPECT_EQ(names_(std::string_view("\r\t\x7f\x03\0", 5)), "enter tab backspace ctrl+c ctrl+space");
    EXPECT_EQ(names_("\x1bx"), "alt+x");
}

TEST(KeyParser, Sequences)
{
    EXPECT_EQ(names_("\x1b[A\x1bOB\x1b[1;5C\x1b[15~\x1b[3~\x1b[Z"), "up down ctrl+right f5 delete shift+tab");
    EXPECT_EQ(names_("\x1b[13;5u\x1b[27;5;13~\x1bOP"), "ctrl+enter ctrl+enter f1");
}

TEST(KeyParser, CutBetweenReads)
{
    x::term::KeyParser parser;

    EXPECT_EQ(names_(parser, "\xc3"), "");
    EXPECT_EQ(names_(parser, "\xa9"), "é");
    EXPECT_EQ(names_(parser, "\x1b[1"), "");
    EXPECT_TRUE(parser.pending());
    EXPECT_EQ(names_(parser, ";5A"), "ctrl+up");
    EXPECT_FALSE(parser.pending());
}

TEST(KeyParser, LoneEscape)
{
    x::term::KeyParser parser;

    EXPECT_EQ(names_(parser, "\x1b"), "");
    const std::vector<x::term::Event> events = parser.flush();
    ASSERT_EQ(events.size(), 1u);
    EXPECT_TRUE(x::term::is_key(events[0], "escape"));
    EXPECT_TRUE(parser.flush().empty());
    EXPECT_EQ(names_(parser, "\x1b["), "");
    EXPECT_TRUE(x::term::is_key(parser.flush().at(0), "alt+["));
    EXPECT_EQ(names_("\x1b\x1b[A"), "escape up");
}

TEST(KeyParser, ReportsAndBrokenInput)
{
    x::term::KeyParser parser;

    EXPECT_EQ(names_("\x1b[?62c\x1b[I\x1b[O\x1b[5;9R"), "");
    EXPECT_EQ(names_("\x1b[1\x01" "a"), "ctrl+a a");
    EXPECT_EQ(names_(parser, "\x1b[" + std::string(70, '1')), "");
    EXPECT_FALSE(parser.pending());
}

/* ------------------------------- mouse ------------------------------- */

TEST(KeyParser, Mouse)
{
    EXPECT_EQ(mouse_("\x1b[<0;3;4M"), (x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {2, 3}}));
    EXPECT_EQ(mouse_("\x1b[<2;1;1m"), (x::term::Mouse{x::term::MouseButton::Right, x::term::MouseAction::Release, {0, 0}}));
    EXPECT_EQ(mouse_("\x1b[<65;1;1M").button, x::term::MouseButton::WheelDown);
    EXPECT_EQ(mouse_("\x1b[<32;2;2M").action, x::term::MouseAction::Move);
    EXPECT_EQ(mouse_("\x1b[<35;2;2M").button, x::term::MouseButton::None);
    EXPECT_TRUE(mouse_("\x1b[<16;1;1M").ctrl);
}

/* ------------------------------- paste ------------------------------- */

TEST(KeyParser, Paste)
{
    x::term::KeyParser parser;
    const std::vector<x::term::Event> events = parser.feed("\x1b[200~a\nb\x1b[201~");

    ASSERT_EQ(events.size(), 1u);
    EXPECT_EQ(std::get<x::term::Paste>(events[0]).text, "a\nb");
    EXPECT_FALSE(std::get<x::term::Paste>(events[0]).cut);
}

TEST(KeyParser, PasteCutAtItsMarkers)
{
    x::term::KeyParser parser;

    EXPECT_TRUE(parser.feed("\x1b[20").empty());
    EXPECT_TRUE(parser.feed("0~ab\x1b[2").empty());
    EXPECT_TRUE(parser.flush().empty()); // a paste is never flushed
    const std::vector<x::term::Event> events = parser.feed("01~c");
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(std::get<x::term::Paste>(events[0]).text, "ab");
    EXPECT_TRUE(x::term::is_key(events[1], "c"));
}

TEST(KeyParser, PasteTooLongIsCut)
{
    static constexpr std::size_t LIMIT = 4 * 1024 * 1024;
    x::term::KeyParser parser;

    EXPECT_TRUE(parser.feed("\x1b[200~").empty());
    EXPECT_TRUE(parser.feed(std::string(LIMIT, 'a')).empty());
    EXPECT_TRUE(parser.feed(std::string(100, 'b')).empty());
    const std::vector<x::term::Event> events = parser.feed("\x1b[201~z");
    ASSERT_EQ(events.size(), 2u);
    EXPECT_EQ(std::get<x::term::Paste>(events[0]).text, std::string(LIMIT, 'a'));
    EXPECT_TRUE(std::get<x::term::Paste>(events[0]).cut);
    EXPECT_TRUE(x::term::is_key(events[1], "z"));

    // The next one starts clean, a paste of the exact limit is whole
    EXPECT_TRUE(parser.feed("\x1b[200~").empty());
    EXPECT_TRUE(parser.feed(std::string(LIMIT, 'c')).empty());
    const std::vector<x::term::Event> whole = parser.feed("\x1b[201~");
    ASSERT_EQ(whole.size(), 1u);
    EXPECT_FALSE(std::get<x::term::Paste>(whole[0]).cut);
}

/* ------------------------------- answers of the terminal ------------------------------- */

TEST(KeyParser, AnswersAreNotKeys)
{
    EXPECT_EQ(names_("\x1b]11;rgb:0000/0000/0000\x07" "a"), "a"); // colour
    EXPECT_EQ(names_("\x1b]10;rgb:ffff/ffff/ffff\x1b\\b"), "b");
    EXPECT_EQ(names_("\x1bP>|xterm(388)\x1b\\c"), "c"); // version
    EXPECT_EQ(names_("\x1b_Gi=1;OK\x1b\\d"), "d"); // graphics
    EXPECT_EQ(names_("\x1b[12;40R" "e"), "e"); // cursor position

    x::term::KeyParser parser;
    EXPECT_EQ(names_(parser, "\x1b]11;rgb:"), "");
    EXPECT_EQ(names_(parser, "0000\x07x"), "x");
}

TEST(KeyParser, PositionAsked)
{
    x::term::KeyParser parser;

    EXPECT_EQ(names_(parser, "\x1b[1;5R"), "ctrl+f3");
    parser.expectPosition();
    EXPECT_EQ(names_(parser, "\x1b[1;5R"), "");
    EXPECT_EQ(names_(parser, "\x1b[1;5R"), "ctrl+f3"); // one answer for one question
}

TEST(KeyParser, TypedIsNotAnAnswer)
{
    EXPECT_EQ(names_("\x1b]a"), "alt+] a");
    EXPECT_EQ(names_("\x1b]1\r"), "alt+] 1 enter"); // no answer holds an Enter

    x::term::KeyParser parser;
    EXPECT_EQ(names_(parser, "\x1b]1"), "");
    EXPECT_EQ(parser.flush().size(), 2U); // Alt + ], 1
    EXPECT_FALSE(parser.pending());
}

TEST(KeyParser, EndlessAnswerIsBounded)
{
    x::term::KeyParser parser;

    EXPECT_EQ(names_(parser, "\x1b]52;c;" + std::string(1 << 20, 'A')), "");
    EXPECT_TRUE(parser.flush().empty()); // too long to have been typed

    EXPECT_EQ(names_(parser, "\x1b]52;c;" + std::string(1 << 20, 'A')), "");
    EXPECT_EQ(names_(parser, "\x07z"), "z");
}
