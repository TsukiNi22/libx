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
##  @file Qr.cpp

File Description:
##  Unit tests of Qr
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/Qr.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Qr ------------------------------- */

TEST(Qr, Encode)
{
    const std::optional<x::security::Qr> qr = x::security::Qr::encode("https://192.168.1.2:47800/#code");

    ASSERT_TRUE(qr);
    EXPECT_GE(qr->size(), 21);
    EXPECT_TRUE(qr->dark(0, 0)); // finder pattern
    EXPECT_FALSE(qr->dark(1, 1));
    EXPECT_FALSE(qr->dark(-1, 0));
    EXPECT_FALSE(qr->dark(qr->size(), 0));
}

TEST(Qr, Drawn)
{
    const std::optional<x::security::Qr> qr = x::security::Qr::encode("text");

    ASSERT_TRUE(qr);
    EXPECT_TRUE(qr->svg().starts_with("<svg "));
    EXPECT_NE(qr->svg(0).find("viewBox=\"0 0 21 21\""), std::string::npos);
    EXPECT_NE(qr->terminal().find('\n'), std::string::npos);
}

TEST(Qr, Refused)
{
    EXPECT_FALSE(x::security::Qr::encode(""));
    EXPECT_FALSE(x::security::Qr::encode(std::string(3000, 'x')));
    EXPECT_FALSE(x::security::Qr::encode(std::string_view("a\0b", 3)));
}
