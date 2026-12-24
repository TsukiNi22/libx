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
##  @file bytes.cpp

File Description:
##  Raw bytes, their hexadecimal and base64 texts
\**************************************************************/

#define _Attribute
#define _SManip
#include <utils/utils.hpp>
#include "x/security/crypto/bytes.hpp"
#include <openssl/crypto.h>

_nodiscard std::string x::security::to_hex(std::string_view data)
{
    constexpr std::string_view digits = "0123456789abcdef";
    std::string text;

    text.reserve(data.size() * 2);
    for (const char c: data) {
        text += digits[static_cast<unsigned char>(c) >> 4];
        text += digits[static_cast<unsigned char>(c) & 0x0F];
    }
    return text;
}

_nodiscard static int hex_value(const char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

_nodiscard std::optional<x::security::Bytes> x::security::from_hex(std::string_view text)
{
    if (text.size() % 2 != 0) return std::nullopt;

    x::security::Bytes data;

    data.reserve(text.size() / 2);
    for (std::size_t i = 0; i < text.size(); i += 2) {
        const int high = hex_value(text[i]);
        const int low = hex_value(text[i + 1]);

        if (high < 0 || low < 0) return std::nullopt;
        data += static_cast<char>((high << 4) | low);
    }
    return data;
}

_nodiscard std::string x::security::to_base64(std::string_view data)
{
    if (data.empty()) return "";
    return utils::smanip::codec::Base64Codec().encode(std::string(data));
}

_nodiscard std::optional<x::security::Bytes> x::security::from_base64(std::string_view text)
{
    constexpr std::string_view alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; // xstyle: ignore LU-BASE64 - alphabet of the strict check, the codec does the work

    if (text.empty()) return x::security::Bytes{};
    if (text.size() % 4 != 0) return std::nullopt;

    // Strict: the alphabet only, one or two '=' at the very end
    std::size_t padding = 0;

    if (text.ends_with("==")) padding = 2;
    else if (text.ends_with('=')) padding = 1;
    if (text.substr(0, text.size() - padding).find_first_not_of(alphabet) != std::string_view::npos) return std::nullopt;
    return utils::smanip::codec::Base64Codec().decode(std::string(text));
}

void x::security::wipe(std::string& secret) noexcept
{
    if (!secret.empty()) ::OPENSSL_cleanse(secret.data(), secret.size());
    secret.clear();
}
