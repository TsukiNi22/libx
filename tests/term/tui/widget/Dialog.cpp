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
##  @file Dialog.cpp

File Description:
##  Unit tests of Dialog
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/widget/Dialog.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

static x::term::Answer press_(x::term::Dialog& dialog, const char* name)
{
    return dialog.handle(*x::term::parse_key(name));
}

/* ------------------------------- Dialog ------------------------------- */

TEST(Dialog, YesOrNo)
{
    x::term::Dialog dialog = x::term::Dialog::confirm("Delete?");

    EXPECT_EQ(press_(dialog, "enter"), x::term::Answer::Open);
    EXPECT_EQ(press_(dialog, "y"), x::term::Answer::Accepted);
    EXPECT_EQ(press_(dialog, "n"), x::term::Answer::Cancelled);
    EXPECT_EQ(press_(dialog, "escape"), x::term::Answer::Cancelled);
}

TEST(Dialog, WordToType)
{
    x::term::Dialog dialog = x::term::Dialog::confirm("Delete?", {}, "ok");

    EXPECT_EQ(press_(dialog, "o"), x::term::Answer::Open);
    EXPECT_EQ(press_(dialog, "enter"), x::term::Answer::Open);
    EXPECT_EQ(press_(dialog, "k"), x::term::Answer::Open);
    EXPECT_EQ(press_(dialog, "enter"), x::term::Answer::Accepted);
}

TEST(Dialog, Input)
{
    x::term::Dialog dialog = x::term::Dialog::input("Name", "a");
    x::term::Grid grid(x::term::Size{60, 12});

    EXPECT_EQ(press_(dialog, "b"), x::term::Answer::Open);
    EXPECT_EQ(press_(dialog, "enter"), x::term::Answer::Accepted);
    EXPECT_EQ(dialog.value(), "ab");
    EXPECT_TRUE(dialog.draw(grid, x::term::dark_theme()).has_value());
    EXPECT_NE(grid.plain().find("Name"), std::string::npos);
    EXPECT_NE(grid.plain().find("Cancel"), std::string::npos);
}

TEST(Dialog, TextInTheLanguageAndScrolled)
{
    std::vector<std::string> lines;
    for (int i = 0; i < 30; ++i)
        lines.push_back("line " + std::to_string(i));
    x::term::Dialog dialog = x::term::Dialog::text("Log", lines);
    x::term::Grid grid(x::term::Size{40, 10});
    const x::design::Texts french(x::design::Language::Fr);

    EXPECT_FALSE(dialog.draw(grid, x::term::dark_theme(), french).has_value());
    EXPECT_NE(grid.plain().find("Fermer"), std::string::npos);
    EXPECT_NE(grid.plain().find("line 0"), std::string::npos);
    for (int i = 0; i < 100; ++i)
        EXPECT_EQ(press_(dialog, "down"), x::term::Answer::Open);
    grid.clear();
    (void)dialog.draw(grid, x::term::dark_theme());
    EXPECT_NE(grid.plain().find("line 29"), std::string::npos);
    EXPECT_EQ(press_(dialog, "enter"), x::term::Answer::Accepted);
}

TEST(Dialog, TooSmallAFrame)
{
    x::term::Dialog dialog = x::term::Dialog::input("Name");
    x::term::Grid grid(x::term::Size{1, 1});

    EXPECT_FALSE(dialog.draw(grid, x::term::dark_theme()).has_value());
}
