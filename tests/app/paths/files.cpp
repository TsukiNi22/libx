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
##  @file files.cpp

File Description:
##  Unit tests of files
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <system_error>

/* ------------------------------- files ------------------------------- */

TEST(files, WriteThenRead)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("a/b/file.txt");
    const std::string content("line\n\0binary\r\n", 14);

    EXPECT_EQ(x::app::read_file(file), std::nullopt);
    x::app::write_file(file, content);
    EXPECT_EQ(x::app::read_file(file), content);
    x::app::write_file(file, "new");
    EXPECT_EQ(x::app::read_file(file), "new");

    // No temporary file left
    EXPECT_EQ(std::distance(std::filesystem::directory_iterator(file.parent_path()), std::filesystem::directory_iterator{}), 1);
}

TEST(files, ReadLimitAndFolder)
{
    x::testkit::Sandbox sandbox;

    x::app::write_file(sandbox.path("file"), "12345");
    EXPECT_THROW((void)x::app::read_file(sandbox.path("file"), 4), utils::exception::IException);
    EXPECT_THROW((void)x::app::read_file(sandbox.path("home")), utils::exception::IException);
}

#ifndef _WIN32

    TEST(files, Permissions)
    {
        x::testkit::Sandbox sandbox;
        const std::filesystem::perms mask = std::filesystem::perms::all;

        x::app::write_file(sandbox.path("private"), "x");
        EXPECT_EQ(std::filesystem::status(sandbox.path("private")).permissions() & mask,
            std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);

        x::app::make_private_folder(sandbox.path("folder/inner"));
        EXPECT_EQ(std::filesystem::status(sandbox.path("folder/inner")).permissions() & mask, std::filesystem::perms::owner_all);
    }

    TEST(files, LinkKept)
    {
        x::testkit::Sandbox sandbox;
        const std::filesystem::path real = sandbox.path("dotfiles/config");
        const std::filesystem::path link = sandbox.path("config");

        x::app::write_file(real, "old");
        std::filesystem::create_symlink("dotfiles/config", link);
        x::app::write_file(link, "new");
        EXPECT_TRUE(std::filesystem::is_symlink(link));
        EXPECT_EQ(x::app::read_file(real), "new");
    }

    TEST(files, LinkLoop)
    {
        x::testkit::Sandbox sandbox;

        std::filesystem::create_symlink("b", sandbox.path("a"));
        std::filesystem::create_symlink("a", sandbox.path("b"));
        EXPECT_THROW(x::app::write_file(sandbox.path("a"), "x"), utils::exception::IException);
    }

#endif
