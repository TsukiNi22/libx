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
##  @file Routine.cpp

File Description:
##  Unit tests of Routine
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/eyes/routine/Routine.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>

/* ------------------------------- Routine ------------------------------- */

class FakeActor: public x::eyes::Actor {
    public:
        std::vector<std::string> done;

        _nodiscard bool perform(const x::eyes::Step& step) override
        {
            if (step.kind == "throw") throw std::runtime_error("thrown"); // xstyle: ignore LU-EXCEPTION (a foreign exception is what is tested)
            if (step.kind == "fail") return false;
            this->done.push_back(step.kind);
            return true;
        }

        _nodiscard std::string error(void) const override {return "no such control";};
};

_nodiscard static bool allow(const x::eyes::Step&)
{
    return true;
}

TEST(Routine, ParseAndWrite)
{
    const x::eyes::Routine routine = x::eyes::Routine::parse(
        "# a comment\n"
        "open https://example.org/#part\n"
        "\n"
        "type \"input:1\" \"say \\\"hi\\\"\\n\" # at the end\n"
        "key \"\" Enter\r\n");

    ASSERT_EQ(routine.steps.size(), 3u);
    EXPECT_EQ(routine.steps[0].target, "https://example.org/#part");
    EXPECT_EQ(routine.steps[1].text, "say \"hi\"\n");
    EXPECT_EQ(routine.steps[2].target, "");
    EXPECT_EQ(routine.steps[2].text, "Enter");

    const x::eyes::Routine again = x::eyes::Routine::parse(routine.text());

    ASSERT_EQ(again.steps.size(), 3u);
    for (std::size_t i = 0; i < 3; i++) {
        EXPECT_EQ(again.steps[i].kind, routine.steps[i].kind);
        EXPECT_EQ(again.steps[i].target, routine.steps[i].target);
        EXPECT_EQ(again.steps[i].text, routine.steps[i].text);
    }
    EXPECT_TRUE(x::eyes::Routine::parse("").steps.empty());
}

TEST(Routine, BadText)
{
    for (const char* text: {"a b c d\n", "type \"open\n", "type \"a\\q\"\n", "\"\" target\n"}) {
        try {
            static_cast<void>(x::eyes::Routine::parse(text));
            ADD_FAILURE() << "Expected an exception: " << text;
        } catch (const utils::exception::IException& failure) {
            EXPECT_EQ(failure.getCode(), utils::exception::InternalCode::Parser);
        }
    }
}

TEST(Routine, Run)
{
    FakeActor actor;
    x::eyes::RunResult result = x::eyes::Routine::parse("a\nb\n").run(actor, allow);

    EXPECT_TRUE(result.done);
    EXPECT_EQ(result.performed, 2u);
    result = x::eyes::Routine::parse("a\nfail\nb\n").run(actor, allow);
    EXPECT_FALSE(result.done);
    EXPECT_EQ(result.performed, 1u);
    EXPECT_EQ(result.error, "no such control");
    result = x::eyes::Routine::parse("throw\n").run(actor, allow);
    EXPECT_EQ(result.error, "thrown");
}

TEST(Routine, Refused)
{
    FakeActor actor;
    const x::eyes::Routine routine = x::eyes::Routine::parse("a\npay\nb\n");
    const x::eyes::RunResult result = routine.run(actor, [](const x::eyes::Step& step) {return step.kind != "pay";});

    EXPECT_EQ(result.error, "refused");
    EXPECT_EQ(result.performed, 1u);
    EXPECT_EQ(actor.done, std::vector<std::string>{"a"});
    EXPECT_EQ(routine.run(actor, nullptr).error, "refused"); // nobody to ask is a no
    EXPECT_EQ(actor.done.size(), 1u);
}
