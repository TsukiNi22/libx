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
##  @file Assets.cpp

File Description:
##  Unit tests of the Assets: embedded packs, folder of development, answers and their headers
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/web/assets/Assets.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <fstream>
#include <regex>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
#ifndef TESTS_WEB_EMBED
    #error "TESTS_WEB_EMBED: path of web/pack/embed.py"
#endif

static const unsigned char DATA[] = {'z', 'i', 'p'}; // stands for a gzip body

static const std::array<x::web::PackEntry, 2> ENTRIES{{
    {"/app.js", "text/javascript; charset=utf-8", "beef", DATA, sizeof(DATA)},
    {"/index.html", "text/html; charset=utf-8", "cafe", DATA, sizeof(DATA)},
}};

static x::web::Pack pack(void)
{
    return x::web::Pack{ENTRIES};
}

static std::string header(const x::net::Response& reply, std::string_view name)
{
    for (const auto &[key, value]: reply.headers)
        if (key == name) return value;
    return "";
}

static void write(const std::filesystem::path& file, std::string_view content)
{
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary) << content;
}

TEST(Assets, ServesItsPack)
{
    x::web::Assets assets;

    assets.add(pack());

    const x::net::Response reply = assets.answer("GET", "/");
    EXPECT_EQ(reply.status, 200);
    EXPECT_EQ(reply.body, "zip");
    EXPECT_EQ(reply.type, "text/html; charset=utf-8");
    EXPECT_EQ(header(reply, "Content-Encoding"), "gzip");
    EXPECT_EQ(header(reply, "ETag"), "\"cafe\"");
    EXPECT_EQ(header(reply, "Cache-Control"), "no-cache");
    EXPECT_EQ(header(reply, "Content-Security-Policy"), ""); // the one of the server
}

TEST(Assets, QueryAndFragmentAreIgnored)
{
    x::web::Assets assets;

    assets.add(pack());
    EXPECT_EQ(assets.answer("GET", "/app.js?v=2").status, 200);
    EXPECT_EQ(assets.answer("GET", "/app.js#part").status, 200);
}

TEST(Assets, NotModified)
{
    x::web::Assets assets;

    assets.add(pack());
    for (const std::string_view tags: {"\"cafe\"", "W/\"cafe\"", "\"old\", \"cafe\"", "*"}) {
        const x::net::Response reply = assets.answer("GET", "/index.html", tags);
        EXPECT_EQ(reply.status, 304) << tags;
        EXPECT_TRUE(reply.body.empty()) << tags;
    }
    EXPECT_EQ(assets.answer("GET", "/index.html", "\"old\"").status, 200);
}

TEST(Assets, HeadAnswersAsGet)
{
    x::web::Assets assets;

    assets.add(pack());

    const x::net::Response reply = assets.answer("HEAD", "/app.js");
    EXPECT_EQ(reply.status, 200);
    EXPECT_EQ(reply.body, "zip"); // the server drops it and keeps its length
    EXPECT_EQ(header(reply, "Content-Length"), "");
}

TEST(Assets, Refused)
{
    x::web::Assets assets;

    assets.add(pack());
    EXPECT_EQ(assets.answer("POST", "/app.js").status, 405);
    EXPECT_EQ(header(assets.answer("DELETE", "/app.js"), "Allow"), "GET, HEAD");
    for (const std::string_view path: {"", "app.js", "/no.js", "/../app.js", "/a/../app.js", "/./app.js", "//app.js", "/.env", "/tests/a.js", "/a\\b", "/c:x", "/app.js/"})
        EXPECT_EQ(assets.answer("GET", path).status, 404) << path;
    EXPECT_EQ(assets.answer("GET", "/" + std::string(600, 'a')).status, 404);
}

TEST(Assets, NoStore)
{
    x::web::Assets assets;

    assets.add(pack());
    assets.setNoStore();

    const x::net::Response reply = assets.answer("GET", "/index.html", "\"cafe\"");
    EXPECT_EQ(reply.status, 200);
    EXPECT_EQ(header(reply, "Cache-Control"), "no-store");
    EXPECT_EQ(header(reply, "ETag"), "");
}

TEST(Assets, PrefixedPack)
{
    x::web::Assets assets;

    assets.add(pack(), "/lib");
    EXPECT_EQ(assets.answer("GET", "/lib/app.js").status, 200);
    EXPECT_EQ(assets.answer("GET", "/app.js").status, 404);
    EXPECT_EQ(assets.answer("GET", "/libapp.js").status, 404);
    EXPECT_EQ(assets.paths(), (std::vector<std::string>{"/lib/app.js", "/lib/index.html"}));
}

TEST(Assets, WrongPrefix)
{
    x::web::Assets assets;

    for (const std::string& prefix: {"lib", "/lib/", "/..", "/"}) {
        try {
            assets.add(pack(), prefix);
            FAIL() << "Expected an exception: " << prefix;
        } catch (const utils::exception::IException& e) {
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
        }
    }
}

TEST(Assets, Library)
{
    x::web::Assets assets;

    assets.addLibrary();
    EXPECT_EQ(assets.answer("GET", "/x/x.css").status, 200);
    EXPECT_EQ(assets.answer("GET", "/x/x.js").status, 200);
}

TEST(Assets, Folder)
{
    x::testkit::Sandbox sandbox;
    x::web::Assets assets;

    write(sandbox.path("web/index.html"), "<p>dev</p>");
    write(sandbox.path("web/js/a.js"), "a");
    write(sandbox.path("web/.hidden"), "secret");
    write(sandbox.path("web/tests/t.js"), "t");
    assets.add(pack());
    assets.addLibrary();
    assets.setFolder(sandbox.path("web"));

    const x::net::Response reply = assets.answer("GET", "/");
    EXPECT_EQ(reply.body, "<p>dev</p>");
    EXPECT_EQ(header(reply, "Content-Encoding"), "");
    EXPECT_EQ(assets.answer("GET", "/js/a.js").body, "a");
    // The pack of the application is replaced, not the one of libx
    EXPECT_EQ(assets.answer("GET", "/app.js").status, 404);
    EXPECT_EQ(assets.answer("GET", "/x/x.js").status, 200);
    EXPECT_EQ(assets.answer("GET", "/.hidden").status, 404);
    EXPECT_EQ(assets.answer("GET", "/tests/t.js").status, 404);
    EXPECT_EQ(assets.answer("GET", "/js").status, 404);

    const std::vector<std::string> paths = assets.paths();
    EXPECT_NE(std::ranges::find(paths, "/js/a.js"), paths.end());
    EXPECT_EQ(std::ranges::find(paths, "/.hidden"), paths.end());
}

TEST(Assets, FolderWithoutIndex)
{
    x::testkit::Sandbox sandbox;
    x::web::Assets assets;

    try {
        assets.setFolder(sandbox.path());
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
}

#ifndef UTILS_WINDOWS
    TEST(Assets, LinkOutOfTheFolder)
    {
        x::testkit::Sandbox sandbox;
        x::web::Assets assets;

        write(sandbox.path("secret.txt"), "secret");
        write(sandbox.path("web/index.html"), "i");
        std::filesystem::create_symlink(sandbox.path("secret.txt"), sandbox.path("web/link.txt"));
        assets.setFolder(sandbox.path("web"));
        EXPECT_EQ(assets.answer("GET", "/link.txt").status, 404);
    }
#endif

TEST(Assets, SameTypesAsThePacker)
{
    std::ifstream file(TESTS_WEB_EMBED);
    const std::regex row{R"re(^\s+"(\.\w+)": "([^"]+)",)re"};
    std::smatch match;
    std::string line;
    std::size_t rows = 0;

    ASSERT_TRUE(file.is_open());
    while (std::getline(file, line)) {
        if (!std::regex_search(line, match, row)) continue;
        EXPECT_EQ(x::net::content_type("/file" + match[1].str()), match[2].str()) << line;
        ++rows;
    }
    EXPECT_EQ(rows, 21u);
}
