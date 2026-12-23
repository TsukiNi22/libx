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
##  @file system.cpp

File Description:
##  Windows side of the system calls of x::security
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/platform/system.hpp"
#include "x/security/crypto/bytes.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>

_nodiscard static std::optional<std::string> crypt_data(std::string_view data, const bool encrypt)
{
    DATA_BLOB in{static_cast<DWORD>(data.size()), reinterpret_cast<BYTE*>(const_cast<char*>(data.data()))};
    DATA_BLOB out{0, nullptr};
    const BOOL done = encrypt
        ? ::CryptProtectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)
        : ::CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out);

    if (!done) return std::nullopt;

    std::string result(reinterpret_cast<const char*>(out.pbData), out.cbData);

    ::SecureZeroMemory(out.pbData, out.cbData);
    (void)::LocalFree(out.pbData);
    return result;
}

_nodiscard bool x::security::platform::keyring_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return false;
}

_nodiscard std::optional<std::string> x::security::platform::keyring_get(const std::string&, const std::string&, const std::string&) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::nullopt;
}

_nodiscard bool x::security::platform::keyring_set(const std::string&, const std::string&, const std::string&, std::string_view) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return false;
}

void x::security::platform::keyring_remove(const std::string&, const std::string&, const std::string&)
{
    /* Nothing */
}

_nodiscard bool x::security::platform::protects(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return true;
}

_nodiscard std::string x::security::platform::protect(std::string_view plain)
{
    const std::optional<std::string> sealed = crypt_data(plain, true);

    if (!sealed) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "CryptProtectData failed");
    return x::security::to_base64(*sealed);
}

_nodiscard std::optional<std::string> x::security::platform::unprotect(std::string_view stored)
{
    const std::optional<x::security::Bytes> sealed = x::security::from_base64(stored);

    if (!sealed) return std::nullopt;
    return crypt_data(*sealed, false);
}
