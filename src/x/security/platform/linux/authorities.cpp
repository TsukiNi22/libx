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
##  @file authorities.cpp

File Description:
##  Authorities of the system: the folder and the file OpenSSL was built to read
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/platform/authorities.hpp"

// xstyle: ignore-next 1 CPP-SINGLE-STATEMENT (one body per system, chosen by CMake)
void x::security::platform::load_authorities(SSL_CTX* context)
{
    if (::SSL_CTX_set_default_verify_paths(context) != 1) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No authorities of the system");
}
