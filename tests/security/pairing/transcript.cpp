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
##  @file transcript.cpp

File Description:
##  Unit tests of transcript
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/transcript.hpp"
#include <gtest/gtest.h>

/* ------------------------------- transcript ------------------------------- */

TEST(transcript, Layout)
{
    EXPECT_EQ(x::security::auth_transcript("xdesk", "S", "C", "F", x::security::Side::Client), "xdesk-auth-v1|clientSCF");
    EXPECT_EQ(x::security::auth_transcript("xmouse", "S", "C", "F", x::security::Side::Server), "xmouse-auth-v1|serverSCF");
}

TEST(transcript, RawBytes)
{
    const std::string nonce("\0\x01", 2);

    EXPECT_EQ(x::security::auth_transcript("a", nonce, nonce, "", x::security::Side::Client).size(), std::string("a-auth-v1|client").size() + 4);
}
