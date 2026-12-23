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
##  @file IWindows.cpp

File Description:
##  Unit tests of the window access
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeWindows.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>

/* ------------------------------- IWindows ------------------------------- */

TEST(IWindows, InfoOfOneWindow)
{
    x::testkit::FakeWindows windows;
    const std::uint64_t id = windows.open({.title = "editor", .frame = {}});

    ASSERT_TRUE(windows.info(id).has_value());
    EXPECT_EQ(windows.info(id)->title, "editor");
    EXPECT_FALSE(windows.info(id + 1).has_value());
}

TEST(IWindows, NoSessionNoBackend)
{
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = {}, .shell = {}}, error);

    EXPECT_EQ(windows, nullptr);
    EXPECT_EQ(error, "no graphical session");
}

// A backend of what every desktop has
class BareWindows final: public x::desktop::IWindows {
    public:
        std::vector<x::desktop::WindowInfo> list(void) override           {return {};};
        bool activate(const std::uint64_t) override                       {return true;};
        bool place(const std::uint64_t, const x::desktop::Rect&) override {return true;};
        bool close(const std::uint64_t) override                          {return true;};
        std::string name(void) const override                             {return "bare";};
};

TEST(IWindows, NoWorkspaceNoFocusByDefault)
{
    BareWindows windows;

    EXPECT_FALSE(windows.moveToWorkspace(1, 2));
    EXPECT_FALSE(windows.focused().has_value());
}

TEST(IWindows, FocusAndWorkspace)
{
    x::testkit::FakeWindows windows;
    const std::uint64_t id = windows.open({.title = "editor", .frame = {}});

    EXPECT_FALSE(windows.focused().has_value());
    ASSERT_TRUE(windows.activate(id));
    EXPECT_EQ(windows.focused(), id);
    EXPECT_TRUE(windows.moveToWorkspace(id, 3));
    EXPECT_EQ(windows.info(id)->workspace, 3);
    EXPECT_FALSE(windows.moveToWorkspace(id, 0));
    EXPECT_FALSE(windows.moveToWorkspace(id + 1, 1));
    ASSERT_TRUE(windows.close(id));
    EXPECT_FALSE(windows.focused().has_value());
}
