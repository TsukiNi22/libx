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
##  @file fetch.cpp

File Description:
##  Unit tests of the downloads
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/update/fetch.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>

// The fake curl is a shell script
#if !defined(_WIN32)

    class FetchTest: public ::testing::Test {
        protected:
            x::testkit::Sandbox _sandbox;
            x::suite::CurlOptions _options;

            void SetUp(void) override
            {
                this->_options.curl = this->_sandbox.path("curl").string();
            }

            // $file: what follows --output
            void curl(const std::string& body)
            {
                const std::string script = "#!/bin/sh\necho \"$@\" > '" + this->_sandbox.path("args").string() + "'\n"
                    "while [ $# -gt 1 ]; do [ \"$1\" = --output ] && file=\"$2\"; shift; done\n" + body + "\n";

                x::app::write_file(this->_options.curl, script);
                std::filesystem::permissions(this->_options.curl, std::filesystem::perms::owner_all);
            }
    };

    /* ------------------------------- Fetch ------------------------------- */

    TEST_F(FetchTest, Content)
    {
        this->curl("printf 'content' > \"$file\"");

        EXPECT_EQ(x::suite::curl_fetch(this->_options)("https://releases.test/a", 100), "content");
        const std::string args = x::app::read_file(this->_sandbox.path("args")).value();
        EXPECT_NE(args.find("--proto =https --proto-redir =https"), std::string::npos) << args;
        EXPECT_NE(args.find("-- https://releases.test/a\n"), std::string::npos) << args;
    }

    TEST_F(FetchTest, FailureOrTooLarge)
    {
        this->curl("printf 'partial' > \"$file\"\nexit 22");
        EXPECT_FALSE(x::suite::curl_fetch(this->_options)("https://releases.test/a", 100).has_value());

        this->curl("printf 'more than four' > \"$file\"");
        EXPECT_FALSE(x::suite::curl_fetch(this->_options)("https://releases.test/a", 4).has_value());

        this->_options.curl = this->_sandbox.path("missing").string();
        EXPECT_FALSE(x::suite::curl_fetch(this->_options)("https://releases.test/a", 100).has_value());
    }

    TEST_F(FetchTest, OnlyHttps)
    {
        this->curl("printf 'content' > \"$file\"");

        for (const std::string url: {"http://releases.test/a", "file:///etc/passwd", "--config=x", "https://a\nb"})
            EXPECT_FALSE(x::suite::curl_fetch(this->_options)(url, 100).has_value()) << url;
        EXPECT_FALSE(std::filesystem::exists(this->_sandbox.path("args"))); // never run
    }

#endif
