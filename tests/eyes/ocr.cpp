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
##  @file ocr.cpp

File Description:
##  Unit tests of the text reader
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/net/fake.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/eyes/ocr.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

/* ------------------------------- ocr ------------------------------- */

#ifndef _WIN32

    _nodiscard static x::desktop::Image picture(void)
    {
        return {2, 2, std::vector<std::uint8_t>(16, 255)};
    }

    TEST(ocr, Read)
    {
        x::testkit::Sandbox sandbox;

        // tesseract <file> stdout [tsv]
        x::testkit::fake_program(sandbox, "tesseract",
            "if [ \"$3\" = tsv ]; then\n"
            "printf 'level\\tp\\tb\\tp\\tl\\tw\\tl\\tt\\tw\\th\\tc\\ttext\\n'\n"
            "printf '5\\t1\\t1\\t1\\t1\\t1\\t10\\t20\\t30\\t8\\t96\\tPlace\\n'\n"
            "printf '5\\t1\\t1\\t1\\t1\\t2\\t45\\t20\\t30\\t10\\t96\\torder.\\n'\n"
            "printf '5\\t1\\t1\\t1\\t2\\t1\\t10\\t40\\t30\\t8\\t96\\tnow\\n'\n"
            "else printf '  Place order.\\n\\n'; fi");
        EXPECT_EQ(x::eyes::read_area(picture()), "Place order.");
        EXPECT_EQ(x::eyes::find_text(picture(), "place ORDER"), (x::desktop::Rect{10, 20, 65, 10}));
        EXPECT_FALSE(x::eyes::find_text(picture(), "order now").has_value()); // not on one line
        EXPECT_FALSE(x::eyes::find_text(picture(), "").has_value());
        EXPECT_FALSE(x::eyes::read_area(x::desktop::Image{}).has_value());
    }

    TEST(ocr, NoReader)
    {
        x::testkit::Sandbox sandbox;

        sandbox.set("PATH", sandbox.path("empty").string());
        EXPECT_FALSE(x::eyes::read_area(picture()).has_value());
        EXPECT_FALSE(x::eyes::find_text(picture(), "order").has_value());
    }

    TEST(ocr, ReaderThatFails)
    {
        x::testkit::Sandbox sandbox;

        x::testkit::fake_program(sandbox, "tesseract", "exit 1");
        EXPECT_FALSE(x::eyes::read_area(picture()).has_value());
    }

#endif
