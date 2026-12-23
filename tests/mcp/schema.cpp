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
##  @file schema.cpp

File Description:
##  Unit tests of schema
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/schema.hpp"
#include <gtest/gtest.h>

/* ------------------------------- schema ------------------------------- */

_nodiscard static x::app::Value sample(void)
{
    return x::mcp::object_schema({
        {"name", x::mcp::string_property("who")},
        {"count", x::mcp::integer_property("how many")},
        {"ratio", x::mcp::number_property("part")},
        {"force", x::mcp::boolean_property("anyway")},
        {"extra", x::mcp::object_property("more")},
        {"tags", x::mcp::array_property(x::mcp::string_property("tag"), "labels")},
    }, {"name"});
}

TEST(schema, Built)
{
    const x::app::Value schema = sample();

    EXPECT_EQ(schema["type"], "object");
    EXPECT_EQ(schema["properties"]["count"]["type"], "integer");
    EXPECT_EQ(schema["properties"]["tags"]["items"]["type"], "string");
    EXPECT_EQ(schema["required"][0], "name");
    EXPECT_FALSE(x::mcp::object_schema().contains("required"));
}

TEST(schema, Accepted)
{
    const x::app::Value arguments = {{"name", "a"}, {"count", 2}, {"ratio", 0.5}, {"force", true},
        {"extra", x::app::Value::object()}, {"tags", {"x"}}, {"unknown", 1}};

    EXPECT_FALSE(x::mcp::check_arguments(sample(), arguments).has_value());
}

TEST(schema, Refused)
{
    EXPECT_EQ(x::mcp::check_arguments(sample(), x::app::Value::array()).value_or(""), "the arguments must be an object");
    EXPECT_EQ(x::mcp::check_arguments(sample(), x::app::Value::object()).value_or(""), "missing argument: name");
    EXPECT_EQ(x::mcp::check_arguments(sample(), {{"name", 1}}).value_or(""), "argument name: expected string");
    EXPECT_EQ(x::mcp::check_arguments(sample(), {{"name", "a"}, {"count", 1.5}}).value_or(""), "argument count: expected integer");
    EXPECT_EQ(x::mcp::check_arguments(sample(), {{"name", "a"}, {"tags", {1}}}).value_or(""), "argument tags[]: expected string");
}
