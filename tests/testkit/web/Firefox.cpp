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
##  @file Firefox.cpp

File Description:
##  The components of the web interfaces in a real Firefox: errors, names, keyboard, themes
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/web/Browser.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <fstream>

static constexpr std::string_view PAGE = R"html(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>Components</title>
<link rel="stylesheet" href="x.css"><script src="x.js"></script></head>
<body><main><label for="name">Name</label> <input id="name"><div id="switch"></div></main>
<script>document.getElementById("switch").append(x.themeSwitch(), x.languageSwitch());</script>
</body></html>)html";

TEST(Firefox, Components)
{
    #ifndef TESTS_WEB_EXPORT
        GTEST_SKIP() << "the web section is not built";
    #else
        if (!x::testkit::Browser::available()) GTEST_SKIP() << "no Firefox";
        x::testkit::Sandbox sandbox;

        for (const std::string& name: {"x.css", "x.js"})
            std::filesystem::copy_file(std::filesystem::path(TESTS_WEB_EXPORT) / name, sandbox.path(name));
        std::ofstream(sandbox.path("index.html")) << PAGE;

        x::testkit::Browser browser;
        browser.open("file://" + sandbox.path("index.html").string());

        ASSERT_TRUE(browser.waitFor("[data-choice=dark]"));
        EXPECT_EQ(browser.errors(), std::vector<std::string>{});
        EXPECT_EQ(browser.unnamed(), std::vector<std::string>{});

        // A choice with the mouse, then the shortcut of the theme with the keyboard
        browser.click("[data-choice=dark]");
        EXPECT_EQ(browser.execute("return document.documentElement.dataset.theme;"), "dark");
        browser.press("Alt+T");
        EXPECT_EQ(browser.execute("return document.documentElement.dataset.theme;"), "light");

        // The field is reached with Tab
        browser.execute("document.activeElement.blur(); return null;");
        const std::vector<std::string> order = browser.tabOrder(4);
        EXPECT_NE(std::ranges::find(order, "name"), order.end());

        browser.screenshot(sandbox.path("page.png"));
        EXPECT_GT(std::filesystem::file_size(sandbox.path("page.png")), 0u);
    #endif
}
