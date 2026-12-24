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
##  @file code.cpp

File Description:
##  Text of the pairing codes: Crockford base32, grouped by 3
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/pairing/code.hpp"
#include <cctype>

//----------------------------------------------------------------//
/* DEFINE */
#define X_CODE_ALPHABET "0123456789ABCDEFGHJKMNPQRSTVWXYZ" // Crockford base32: 32 symbols, no modulo bias

_cold _nodiscard std::string x::security::random_code(const std::size_t length)
{
    constexpr std::string_view alphabet = X_CODE_ALPHABET;
    const x::security::Bytes raw = x::security::random_bytes(length);
    std::string code;

    for (const char c: raw) code += alphabet[static_cast<unsigned char>(c) % alphabet.size()];
    return x::security::group_code(code);
}

_cold _nodiscard std::string x::security::random_digits(const std::size_t length)
{
    std::string code;

    while (code.size() < length) {
        for (const char c: x::security::random_bytes(length - code.size())) {
            const unsigned char value = static_cast<unsigned char>(c);

            if (value < 250) code += static_cast<char>('0' + value % 10); // 250..255 would favor 0..5
        }
    }
    return x::security::group_code(code);
}

_cold _nodiscard std::string x::security::normalize_code(std::string_view code)
{
    std::string result;

    for (const char c: code) {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

        if (upper == '-' || std::isspace(static_cast<unsigned char>(upper))) continue; // a pasted code may end its line
        if (upper == 'O') result += '0';
        else if (upper == 'I' || upper == 'L') result += '1';
        else result += upper;
    }
    return result;
}

_cold _nodiscard std::string x::security::group_code(std::string_view code)
{
    std::string result;

    for (std::size_t i = 0; i < code.size(); ++i) {
        if (i != 0 && i % 3 == 0) result += '-';
        result += code[i];
    }
    return result;
}
