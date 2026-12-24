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
##  @file AppCommands.cpp

File Description:
##  Unit tests of AppCommands
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/AppCommands.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>

/* ------------------------------- AppCommands ------------------------------- */

_nodiscard static x::mcp::AppCommand command(const std::string& name, const x::mcp::Level risk)
{
    x::mcp::AppCommand command;

    command.name = name;
    command.title = "Title of " + name;
    command.help = "Help of " + name;
    command.risk = risk;
    command.run = [name](const x::app::Value& arguments) {return x::app::Value{{"name", name}, {"given", arguments}};};
    return command;
}

static void expect_refused(x::mcp::AppCommands& commands, x::mcp::AppCommand refused)
{
    try {
        commands.add(std::move(refused));
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
}

TEST(AppCommands, BadCommands)
{
    x::mcp::AppCommands commands;
    x::mcp::AppCommand idle = command("idle", x::mcp::Level::Read);

    idle.run = nullptr;
    commands.add(command("open", x::mcp::Level::Read));
    expect_refused(commands, command("open", x::mcp::Level::Read));
    expect_refused(commands, command("", x::mcp::Level::Read));
    expect_refused(commands, command("a b", x::mcp::Level::Read));
    expect_refused(commands, command(std::string(65, 'a'), x::mcp::Level::Read));
    expect_refused(commands, idle);
    EXPECT_EQ(commands.list().size(), 1u);
}

TEST(AppCommands, Run)
{
    x::mcp::AppCommands commands;

    commands.add(command("look", x::mcp::Level::Read));
    ASSERT_NE(commands.find("look"), nullptr);
    EXPECT_EQ(commands.find("other"), nullptr);
    EXPECT_EQ(commands.run("look", nullptr)["given"], x::app::Value::object()); // nothing: no argument
    EXPECT_THROW((void)commands.run("other", nullptr), utils::exception::ErrorException);
    EXPECT_THROW((void)commands.run("look", 12), utils::exception::ErrorException);
}

TEST(AppCommands, Help)
{
    x::mcp::AppCommands commands;
    x::mcp::AppCommand silent = command("wipe-all", x::mcp::Level::Full);

    silent.help.clear();
    silent.title = "Wipe\nall";
    commands.add(command("look", x::mcp::Level::Read));
    commands.add(silent);
    EXPECT_EQ(commands.help(), "  look      Help of look\n  wipe-all  Wipe all\n");
    EXPECT_TRUE(x::mcp::AppCommands().help().empty());
}

TEST(AppCommands, Exposed)
{
    x::mcp::Registry registry;
    x::mcp::Policy policy;

    {
        x::mcp::AppCommands commands;
        x::mcp::AppCommand broken = command("broken", x::mcp::Level::Read);

        broken.run = [](const x::app::Value&) -> x::app::Value {throw std::runtime_error("no luck");}; // xstyle: ignore LU-EXCEPTION (a foreign exception is what is tested)
        commands.add(command("look", x::mcp::Level::Read));
        commands.add(command("wipe", x::mcp::Level::Full));
        commands.add(broken);
        commands.expose(registry);
    } // the tools outlive the list

    ASSERT_EQ(registry.list(policy).size(), 2u); // the policy stays the judge
    EXPECT_TRUE(registry.call("wipe", {}, policy).failed);

    const x::mcp::ToolResult result = registry.call("look", {}, policy);

    ASSERT_FALSE(result.failed);
    EXPECT_EQ(x::app::Value::parse(result.content[0]["text"].get<std::string>())["name"], "look");
    EXPECT_TRUE(registry.call("broken", {}, policy).failed);
    policy.granted = x::mcp::Level::Full;
    EXPECT_FALSE(registry.call("wipe", {}, policy).failed);
}
