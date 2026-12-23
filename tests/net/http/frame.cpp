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
##  @file frame.cpp

File Description:
##  Unit tests of frame
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/frame.hpp"
#include <gtest/gtest.h>

/* ------------------------------- frame ------------------------------- */

constexpr std::array<char, 4> mask = {'a', 'b', 'c', 'd'};

// Masked frame with any first byte, payload of 125 bytes at most
_nodiscard static std::string raw(const std::uint8_t first, const std::string& payload)
{
    std::string frame{static_cast<char>(first), static_cast<char>(0x80 | payload.size()), 0, 0, 0, 0};

    return frame + payload;
}

_nodiscard static int violation_of(const std::string& bytes, const x::net::FrameLimits& limits = {})
{
    x::net::FrameReader reader(true, limits);

    reader.append(bytes);
    EXPECT_FALSE(reader.next().has_value());
    return reader.violation() ? reader.violation()->code : 0;
}

TEST(frame, RoundTrip)
{
    for (const std::size_t size: {0u, 1u, 125u, 126u, 65535u, 65536u}) {
        x::net::FrameReader server(true);
        x::net::FrameReader client(false);
        const std::string payload(size, 'x');

        server.append(x::net::encode_frame(x::net::Opcode::Binary, payload, mask));
        client.append(x::net::encode_frame(x::net::Opcode::Binary, payload));

        const std::optional<x::net::Message> masked = server.next();
        const std::optional<x::net::Message> plain = client.next();

        ASSERT_TRUE(masked && plain) << size;
        EXPECT_EQ(masked->payload, payload);
        EXPECT_EQ(plain->payload, payload);
        EXPECT_EQ(masked->opcode, x::net::Opcode::Binary);
    }
}

TEST(frame, ByteByByte)
{
    x::net::FrameReader reader(true);
    const std::string frame = x::net::encode_frame(x::net::Opcode::Text, "hello", mask);

    for (std::size_t i = 0; i + 1 < frame.size(); ++i) {
        reader.append(std::string_view(frame).substr(i, 1));
        EXPECT_FALSE(reader.next().has_value());
    }
    reader.append(std::string_view(frame).substr(frame.size() - 1));
    EXPECT_EQ(reader.next()->payload, "hello");
}

TEST(frame, Fragments)
{
    x::net::FrameReader reader(true);

    reader.append(raw(0x01, "hel") + raw(0x89, "ping") + raw(0x80, "lo"));

    const std::optional<x::net::Message> ping = reader.next();
    const std::optional<x::net::Message> text = reader.next();

    ASSERT_TRUE(ping && text);
    EXPECT_EQ(ping->opcode, x::net::Opcode::Ping);
    EXPECT_EQ(text->opcode, x::net::Opcode::Text);
    EXPECT_EQ(text->payload, "hello");
}

TEST(frame, Violations)
{
    EXPECT_EQ(violation_of(x::net::encode_frame(x::net::Opcode::Text, "clear")), 1002); // a client must mask
    EXPECT_EQ(violation_of(raw(0x83, "")), 1002); // unknown opcode
    EXPECT_EQ(violation_of(raw(0xC1, "")), 1002); // reserved bit
    EXPECT_EQ(violation_of(raw(0x09, "")), 1002); // fragmented control frame
    EXPECT_EQ(violation_of(raw(0x80, "")), 1002); // continuation of nothing
    EXPECT_EQ(violation_of(raw(0x01, "a") + raw(0x81, "b")), 1002);
    EXPECT_EQ(violation_of(raw(0x82, "12345"), {.message = 4, .text = 4}), 1009);
    EXPECT_EQ(violation_of(raw(0x81, "12345"), {.message = 100, .text = 4}), 1009);
    EXPECT_EQ(violation_of(raw(0x01, "123") + raw(0x80, "45"), {.message = 100, .text = 4}), 1009);
}

TEST(frame, Close)
{
    const std::string payload = x::net::close_payload(1001, std::string(200, 'r'));

    EXPECT_EQ(payload.size(), 122u);
    EXPECT_EQ(payload.substr(0, 2), std::string("\x03\xe9", 2));
}

TEST(frame, Accept)
{
    EXPECT_EQ(x::net::websocket_accept("dGhlIHNhbXBsZSBub25jZQ=="), "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}
