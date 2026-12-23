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
##  Bytes signed by the two sides of a pairing authentication
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/transcript.hpp"

_cold _nodiscard x::security::Bytes x::security::auth_transcript(std::string_view app, std::string_view serverNonce, std::string_view clientNonce, std::string_view fingerprint, const x::security::Side side)
{
    x::security::Bytes transcript(app);

    transcript += "-auth-v1|";
    transcript += side == x::security::Side::Client ? "client" : "server";
    transcript += serverNonce;
    transcript += clientNonce;
    transcript += fingerprint;
    return transcript;
}
