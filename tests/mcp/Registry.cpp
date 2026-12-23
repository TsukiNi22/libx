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
##  @file Registry.cpp

File Description:
##  Unit tests of Registry
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/Registry.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Registry ------------------------------- */

_nodiscard static x::mcp::Tool tool(const std::string& name, const x::mcp::Level level)
{
    x::mcp::Tool tool;

    tool.name = name;
    tool.description = "test";
    tool.level = level;
    tool.handler = [](const x::mcp::Call&) {return x::mcp::ToolResult::text("done");};
    return tool;
}

static void expect_refused(x::mcp::Registry& registry, x::mcp::Tool refused)
{
    try {
        registry.add(std::move(refused));
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
}

TEST(Registry, BadTools)
{
    x::mcp::Registry registry;
    x::mcp::Tool silent = tool("silent", x::mcp::Level::Read);

    silent.handler = nullptr;
    registry.add(tool(std::string(64, 'a'), x::mcp::Level::Read));
    expect_refused(registry, tool("", x::mcp::Level::Read));
    expect_refused(registry, tool("a b", x::mcp::Level::Read));
    expect_refused(registry, tool(std::string(65, 'a'), x::mcp::Level::Read));
    expect_refused(registry, tool(std::string(64, 'a'), x::mcp::Level::Read));
    expect_refused(registry, silent);
}

TEST(Registry, Levels)
{
    x::mcp::Registry registry;
    x::mcp::Policy policy;

    registry.add(tool("look", x::mcp::Level::Read));
    registry.add(tool("edit", x::mcp::Level::Write));
    registry.add(tool("wipe", x::mcp::Level::Full));
    ASSERT_EQ(registry.list(policy).size(), 1u); // read only by default
    EXPECT_EQ(registry.list(policy)[0]["name"], "look");
    EXPECT_EQ(registry.list(policy)[0]["annotations"]["readOnlyHint"], true);
    EXPECT_TRUE(registry.call("edit", {}, policy).failed);
    policy.granted = x::mcp::Level::Full;
    policy.denied = {"look"};
    EXPECT_EQ(registry.list(policy).size(), 2u);
    EXPECT_EQ(registry.list(policy)[1]["annotations"]["destructiveHint"], true);
    EXPECT_EQ(registry.call("look", {}, policy).content[0]["text"], "failed: tool not allowed: look");
    policy = {.granted = x::mcp::Level::Read, .allowed = {"wipe"}, .denied = {}};
    EXPECT_FALSE(registry.call("wipe", {}, policy).failed);
    policy.denied = {"wipe"};
    EXPECT_TRUE(registry.call("wipe", {}, policy).failed); // closed wins
}

TEST(Registry, Calls)
{
    x::mcp::Registry registry;
    x::mcp::Tool broken = tool("broken", x::mcp::Level::Read);
    x::mcp::Call call;

    broken.schema = x::mcp::object_schema({{"n", x::mcp::integer_property("n")}}, {"n"});
    broken.handler = [](const x::mcp::Call&) -> x::mcp::ToolResult {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Undefined, "boom");
    };
    registry.add(tool("look", x::mcp::Level::Read));
    registry.add(std::move(broken));
    EXPECT_EQ(registry.call("look", call, {}).content[0]["text"], "done");
    EXPECT_EQ(registry.call("absent", call, {}).content[0]["text"], "failed: unknown tool: absent");
    EXPECT_EQ(registry.call("broken", call, {}).content[0]["text"], "failed: missing argument: n");
    call.arguments = {{"n", 1}};
    EXPECT_TRUE(registry.call("broken", call, {}).failed); // the throw is an answer
}

TEST(Registry, Removed)
{
    x::mcp::Registry registry;

    registry.add(tool("look", x::mcp::Level::Read));
    EXPECT_TRUE(registry.remove("look"));
    EXPECT_FALSE(registry.remove("look"));
    EXPECT_TRUE(registry.list({}).empty());
}
