/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file delivery.cpp

File Description:
##  What was sent is what was written: every size and cut, lost acknowledgements, restarts
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/delivery.hpp"
#include "x/app/text.hpp"
#include <gtest/gtest.h>

//----------------------------------------------------------------//
/* DEFINE */
// ASCII, accent, euro, emoji of 4 bytes, a family of several code points, a combining accent
static const std::string MIXED = "a\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x91\xA7" "e\xCC\x81\n";

_nodiscard static std::string text_of_size(const std::size_t size)
{
    std::string text;

    while (text.size() + MIXED.size() <= size) text += MIXED;
    text.append(size - text.size(), 'z');
    return text;
}

// Carries all there is to carry; `lose` acknowledgements are dropped on the way back
static void carry(x::app::Outbox& outbox, x::app::Inbox& inbox, std::vector<std::string>& written, std::size_t lose = 0)
{
    for (std::optional<x::app::Value> frame = outbox.next(); frame.has_value(); frame = outbox.next()) {
        // As on a connection: written as text, read back
        const x::app::Value received = x::app::Value::parse(frame->dump());
        const std::optional<x::app::Value> reply = inbox.receive(received,
            [&written](std::string_view data) { written.emplace_back(data); });

        if (!reply.has_value()) continue;
        if (lose > 0 && reply->at("t") == "x-ack") --lose;
        else (void) outbox.acknowledge(*reply);
    }
}

//----------------------------------------------------------------//
/* TEST */
TEST(Utf8Parts, NeverCutsACharacter)
{
    for (std::size_t max = 1; max <= MIXED.size() + 1; ++max) {
        std::string whole;

        for (std::string_view part: x::app::utf8_parts(MIXED, max)) {
            EXPECT_TRUE(x::app::is_utf8(part)) << "max " << max;
            EXPECT_LE(part.size(), std::max<std::size_t>(max, 4));
            whole += part;
        }
        EXPECT_EQ(whole, MIXED) << "max " << max;
    }
    EXPECT_TRUE(x::app::utf8_parts("", 8).empty());
}

TEST(Utf8Parts, Validity)
{
    EXPECT_TRUE(x::app::is_utf8(MIXED));
    EXPECT_TRUE(x::app::is_utf8("\xEF\xBF\xBD"));
    EXPECT_FALSE(x::app::is_utf8("\xC3"));
    EXPECT_FALSE(x::app::is_utf8("\xA9"));
    EXPECT_FALSE(x::app::is_utf8("\xED\xA0\x80"));
}

TEST(Delivery, EverySizeArrivesWhole)
{
    for (const std::size_t size: {0U, 1U, 4095U, 4096U, 4097U, 32768U, 32769U, 1048576U}) {
        x::app::Outbox outbox;
        x::app::Inbox inbox;
        std::vector<std::string> written;
        const std::string text = text_of_size(size);

        outbox.push(text);
        carry(outbox, inbox, written);
        ASSERT_EQ(written.size(), 1U) << size;
        EXPECT_EQ(written.front(), text) << size;
        EXPECT_EQ(outbox.pending(), 0U) << size;
    }
}

TEST(Delivery, SmallPartsCutInsideNoCharacter)
{
    for (std::size_t part = 4; part < 12; ++part) {
        const x::app::DeliveryLimits limits{.part = part};
        x::app::Outbox outbox(limits);
        x::app::Inbox inbox(limits);
        std::vector<std::string> written;

        outbox.push(text_of_size(200));
        carry(outbox, inbox, written);
        ASSERT_EQ(written.size(), 1U) << part;
        EXPECT_EQ(written.front(), text_of_size(200)) << part;
    }
}

TEST(Delivery, CutInTheMiddleIsSentAgain)
{
    const x::app::DeliveryLimits limits{.part = 8};
    x::app::Outbox outbox(limits);
    x::app::Inbox inbox(limits);
    std::vector<std::string> written;

    outbox.push(text_of_size(100));
    for (std::size_t i = 0; i < 3; ++i)
        EXPECT_EQ(inbox.receive(*outbox.next(), [&written](std::string_view data) { written.emplace_back(data); })->at("t"), "x-pong");
    EXPECT_EQ(outbox.pending(), 1U);
    outbox.reconnected();
    carry(outbox, inbox, written);
    ASSERT_EQ(written.size(), 1U);
    EXPECT_EQ(written.front(), text_of_size(100));
}

TEST(Delivery, ALostAcknowledgementWritesNothingTwice)
{
    x::app::Outbox outbox;
    x::app::Inbox inbox;
    std::vector<std::string> written;

    outbox.push("one");
    outbox.push("two");
    carry(outbox, inbox, written, 2);
    EXPECT_EQ(outbox.pending(), 2U);
    outbox.reconnected();
    carry(outbox, inbox, written);
    EXPECT_EQ(written, (std::vector<std::string>{"one", "two"}));
    EXPECT_EQ(outbox.pending(), 0U);
}

TEST(Delivery, BothSidesRestart)
{
    x::app::Outbox first;
    x::app::Inbox before;
    std::vector<std::string> written;

    first.push("kept");
    carry(first, before, written, 1);

    x::app::Outbox second;
    x::app::Inbox after;

    second.restore(x::app::Value::parse(first.save().dump()));
    after.restore(x::app::Value::parse(before.save().dump()));
    carry(second, after, written);
    EXPECT_EQ(written, std::vector<std::string>{"kept"});
    EXPECT_EQ(second.pending(), 0U);
    EXPECT_EQ(second.push("next"), 2U);
}

TEST(Delivery, WhatCannotBeWrittenIsToldAndGivenBack)
{
    x::app::Outbox outbox;
    x::app::Inbox inbox;

    outbox.push("text");

    const std::optional<x::app::Value> reply = inbox.receive(*outbox.next(),
        [](std::string_view) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "no window");
    });

    ASSERT_TRUE(reply.has_value());

    const std::optional<x::app::Delivery> delivery = outbox.acknowledge(*reply);

    ASSERT_TRUE(delivery.has_value());
    EXPECT_EQ(delivery->error, "no window");
    EXPECT_EQ(delivery->data, "text");
    EXPECT_EQ(outbox.pending(), 0U);
}

TEST(Delivery, Limits)
{
    x::app::Outbox outbox({.part = 4, .message = 16, .queued = 24});
    x::app::Inbox inbox({.message = 8});

    EXPECT_ANY_THROW(outbox.push(std::string(17, 'a')));
    EXPECT_ANY_THROW(outbox.push("\xC3"));
    outbox.push(std::string(16, 'a'));
    EXPECT_ANY_THROW(outbox.push(std::string(9, 'a')));

    std::optional<x::app::Value> reply;

    while (!reply.has_value() || reply->at("t") != "x-ack")
        reply = inbox.receive(*outbox.next(), [](std::string_view) { FAIL() << "written"; });
    EXPECT_EQ(outbox.acknowledge(*reply)->error, "too long");
}

TEST(Delivery, PingAndForeignObjects)
{
    x::app::Inbox inbox;
    const std::function<void(std::string_view)> write = [](std::string_view) { FAIL() << "written"; };

    EXPECT_EQ(inbox.receive(x::app::Value{{"t", "x-ping"}}, write)->at("t"), "x-pong");
    EXPECT_EQ(inbox.receive(x::app::Value{{"t", "other"}}, write), std::nullopt);
    EXPECT_EQ(inbox.receive(x::app::Value::array(), write), std::nullopt);
}

TEST(Backoff, GrowsToACeilingAndStartsAgain)
{
    x::app::Backoff backoff(std::chrono::milliseconds(100), std::chrono::milliseconds(350));

    EXPECT_EQ(backoff.next().count(), 100);
    EXPECT_EQ(backoff.next().count(), 200);
    EXPECT_EQ(backoff.next().count(), 350);
    EXPECT_EQ(backoff.next().count(), 350);
    backoff.reset();
    EXPECT_EQ(backoff.next().count(), 100);
}
