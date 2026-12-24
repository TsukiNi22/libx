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
##  @file local.cpp

File Description:
##  Unit tests of the local service
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/Local.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/mcp/local.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <chrono>
#include <string>

using namespace std::chrono_literals;

/* ------------------------------- LocalService ------------------------------- */

// One request and the line answered, null when none came in time
_nodiscard static x::app::Value ask(x::net::LocalStream& client, std::string& received, const x::app::Value& request)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + 5s;

    if (!client.send(request.dump() + "\n") || !client.drain(5s)) return nullptr;
    while (received.find('\n') == std::string::npos) {
        if (std::chrono::steady_clock::now() > end || !client.receive(received, 20ms)) return nullptr;
    }

    const std::size_t line = received.find('\n');
    const x::app::Value answer = x::app::Value::parse(received.substr(0, line), nullptr, false);

    received.erase(0, line + 1);
    return answer;
}

static void add_tool(x::mcp::Registry& registry, const std::string& name, const x::mcp::Level level)
{
    x::mcp::Tool tool;

    tool.name = name;
    tool.description = "test";
    tool.level = level;
    tool.handler = [](const x::mcp::Call&) {return x::mcp::ToolResult::text("done");};
    registry.add(std::move(tool));
}

TEST(LocalService, ServesUnderThePolicy)
{
    x::testkit::Sandbox sandbox;
    x::mcp::Registry registry;

    add_tool(registry, "look", x::mcp::Level::Read);
    add_tool(registry, "wipe", x::mcp::Level::Full);

    const x::mcp::LocalService service({.name = "my app", .version = "1", .instructions = ""}, registry, {}, sandbox.path("run"));
    const std::vector<x::mcp::RunningApp> apps = x::mcp::running_apps(sandbox.path("run"));

    ASSERT_EQ(apps.size(), 1u);
    EXPECT_EQ(apps[0].name, "my_app");
    EXPECT_GT(apps[0].pid, 0);

    // Two clients at once
    std::optional<x::net::LocalStream> first = x::net::connect_local(apps[0].socket);
    std::optional<x::net::LocalStream> second = x::net::connect_local(apps[0].socket);
    std::string one;
    std::string two;

    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());

    const x::app::Value list = ask(*first, one, {{"jsonrpc", "2.0"}, {"id", 1}, {"method", "tools/list"}});

    ASSERT_TRUE(list.is_object());
    ASSERT_EQ(list["result"]["tools"].size(), 1u);
    EXPECT_EQ(list["result"]["tools"][0]["name"], "look");

    const x::app::Value params = {{"name", "wipe"}};
    const x::app::Value refused = ask(*second, two, {{"jsonrpc", "2.0"}, {"id", 2}, {"method", "tools/call"}, {"params", params}});

    ASSERT_TRUE(refused.is_object());
    EXPECT_EQ(refused["result"]["isError"], true);
}

TEST(LocalService, GoneWithTheObject)
{
    x::testkit::Sandbox sandbox;
    x::mcp::Registry registry;
    std::optional<x::net::LocalStream> client;
    std::filesystem::path socket;
    std::string received;

    {
        const x::mcp::LocalService service({.name = "app", .version = "1", .instructions = ""}, registry, {}, sandbox.path("run"));
        const std::vector<x::mcp::RunningApp> apps = x::mcp::running_apps(sandbox.path("run"));

        ASSERT_EQ(apps.size(), 1u);
        socket = apps[0].socket;
        client = x::net::connect_local(socket);
        ASSERT_TRUE(client.has_value());
    } // a client still connected does not hold the end

    EXPECT_FALSE(std::filesystem::exists(socket));
    EXPECT_TRUE(x::mcp::running_apps(sandbox.path("run")).empty());
}

TEST(LocalService, FilesLeftByADeadProgram)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path run = sandbox.path("run");

    EXPECT_TRUE(x::mcp::running_apps(run).empty()); // no folder
    x::app::write_file(run / "ghost-999999999.sock", "");
    x::app::write_file(run / "kept-999999999.sock", "content");
    x::app::write_file(run / "other.txt", "");
    x::app::write_file(run / "nopid-x.sock", "");
    EXPECT_TRUE(x::mcp::running_apps(run).empty());
    EXPECT_FALSE(std::filesystem::exists(run / "ghost-999999999.sock"));
    EXPECT_TRUE(std::filesystem::exists(run / "kept-999999999.sock"));
    EXPECT_TRUE(std::filesystem::exists(run / "other.txt"));
    EXPECT_TRUE(std::filesystem::exists(run / "nopid-x.sock"));
}
