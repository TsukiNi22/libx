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
##  @file content.cpp

File Description:
##  Unit tests of the clipboard content
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeClipboard.hpp"
#include "x/desktop/clipboard/content.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

static std::string uri_of(const std::filesystem::path& path)
{
    const std::string text = path.generic_string();

    return "file://" + std::string(text.starts_with("/") ? "" : "/") + text;
}

/* ------------------------------- ParseUriList ------------------------------- */

TEST(ParseUriList, LocalFilesOnly)
{
    const std::vector<std::filesystem::path> paths = x::desktop::parse_uri_list(
        "# comment\r\nfile:///a%20b\r\nfile://localhost/c\r\nfile://other/d\r\nhttp://e\r\nfile:/f\r\n");

    EXPECT_EQ(paths, (std::vector<std::filesystem::path>{"/a b", "/c", "/f"}));
    EXPECT_EQ(x::desktop::parse_uri_list("file:///C:/x"), (std::vector<std::filesystem::path>{"C:/x"}));
    EXPECT_TRUE(x::desktop::parse_uri_list("").empty());
}

/* ------------------------------- ReadContent ------------------------------- */

TEST(ReadContent, Empty)
{
    x::testkit::FakeClipboard clipboard;
    const x::desktop::ClipContent content = x::desktop::read_content(clipboard);

    EXPECT_EQ(content.why, "the clipboard is empty");
    EXPECT_TRUE(content.text.empty() && content.picture.empty() && content.files.empty());
}

TEST(ReadContent, Text)
{
    x::testkit::FakeClipboard clipboard;

    clipboard.copy({{"text/plain", "hello"}});
    const x::desktop::ClipContent content = x::desktop::read_content(clipboard);

    EXPECT_EQ(content.text, "hello");
    EXPECT_EQ(content.why, "");
}

TEST(ReadContent, CopiedFiles)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeClipboard clipboard;
    const std::filesystem::path file = sandbox.path("note.txt");

    std::ofstream(file) << "x";
    clipboard.copy({{"text/uri-list", uri_of(file) + "\r\n"}});
    const x::desktop::ClipContent content = x::desktop::read_content(clipboard);

    EXPECT_EQ(content.files, (std::vector<std::filesystem::path>{file}));
    EXPECT_EQ(content.why, "");
}

TEST(ReadContent, FolderAndMissingFile)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeClipboard clipboard;

    clipboard.copy({{"text/uri-list", uri_of(sandbox.path())}});
    EXPECT_EQ(x::desktop::read_content(clipboard).why, "a folder cannot be attached: its path is pasted");
    EXPECT_FALSE(x::desktop::read_content(clipboard).text.empty());

    clipboard.copy({{"text/uri-list", uri_of(sandbox.path("gone"))}});
    EXPECT_EQ(x::desktop::read_content(clipboard).why, "a folder cannot be attached: its path is pasted");

    clipboard.copy({{"text/uri-list", "file://other/file"}});
    EXPECT_EQ(x::desktop::read_content(clipboard).why, "the copied file is not on this computer (moved or deleted)");
}

TEST(ReadContent, Picture)
{
    x::testkit::FakeClipboard clipboard;

    clipboard.copy({{"image/bmp", "BM"}, {"image/png", "PNG-bytes"}});
    const x::desktop::ClipContent content = x::desktop::read_content(clipboard);

    EXPECT_EQ(content.picture, "PNG-bytes");
    EXPECT_EQ(content.pictureType, "image/png");
    EXPECT_EQ(x::desktop::read_content(clipboard, {.text = 16, .picture = 4}).why, "the image of the clipboard is too big (over 4 bytes)");
}

TEST(ReadContent, EmptyPictureFallsBackToTheText)
{
    x::testkit::FakeClipboard clipboard;

    clipboard.copy({{"image/png", ""}});
    EXPECT_EQ(x::desktop::read_content(clipboard).why, "the image of the clipboard is empty");
    clipboard.copy({{"image/png", ""}, {"text/plain", "alt"}});
    EXPECT_EQ(x::desktop::read_content(clipboard).text, "alt");
}

TEST(ReadContent, NothingToPaste)
{
    x::testkit::FakeClipboard clipboard;

    clipboard.copy({{"application/x-thing", "?"}});
    EXPECT_EQ(x::desktop::read_content(clipboard).why, "the clipboard holds application/x-thing: not a text, a picture or files");
    clipboard.copy({{"text/plain", "abc"}});
    EXPECT_EQ(x::desktop::read_content(clipboard, {.text = 2, .picture = 2}).why, "the text of the clipboard is too big (over 2 bytes)");
    clipboard.copy({{"text/html", "<p>"}});
    EXPECT_EQ(x::desktop::read_content(clipboard).why, "the text of the clipboard could not be read");
}
