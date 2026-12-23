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
##  @file random.cpp

File Description:
##  Random bytes and identifiers of the OpenSSL generator
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include <openssl/rand.h>
#include <climits>

_hot _nodiscard x::security::Bytes x::security::random_bytes(const std::size_t size)
{
    x::security::Bytes data(size, '\0');

    if (size == 0) return data;
    if (size > static_cast<std::size_t>(INT_MAX) || ::RAND_bytes(reinterpret_cast<unsigned char*>(data.data()), static_cast<int>(size)) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No random bytes");
    }
    return data;
}
