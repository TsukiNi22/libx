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
##  @file fuzz.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/fuzz.hpp"
#include <exception>
#include <iostream>
#include <random>
#include <array>

// What the parsers give a meaning to
static constexpr std::array<std::string_view, 20> TOKENS = {
    "\"", "'", "\"\"\"", "[", "]", "[[", "{", "}", "=", ",", ".", "#", "\n", "\r\n", "\\", "\xc3\xa9", "\xff", "null", "1e999", "-9223372036854775808",
};

std::string x::testkit::mutate(std::string_view input, const std::uint64_t seed)
{
    std::mt19937_64 random(seed);
    std::string text(input);
    const std::size_t edits = 1 + random() % 4;

    for (std::size_t i = 0; i < edits; ++i) {
        const std::size_t at = text.empty() ? 0 : random() % text.size();
        const std::size_t size = 1 + random() % 8;
        switch (random() % 6) {
            case 0: text.insert(at, TOKENS[random() % TOKENS.size()]); break;
            case 1: text.insert(at, 1, static_cast<char>(random() % 256)); break;
            case 2: text.erase(at, size); break;
            case 3: text.insert(at, text.substr(at, size * 4)); break;
            case 4: text.resize(at); break;
            default: if (!text.empty()) text[at] = static_cast<char>(random() % 256); break;
        }
    }
    return text;
}

void x::testkit::fuzz(const std::vector<std::string>& seeds, const std::size_t iterations,
    const std::function<void(const std::string&)>& target, const std::uint64_t seed)
{
    std::mt19937_64 random(seed);

    if (seeds.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no seed to fuzz");
    for (std::size_t i = 0; i < iterations; ++i) {
        const std::string& origin = seeds[random() % seeds.size()];
        const std::string input = x::testkit::mutate(origin, random());
        try {
            target(input);
        } catch (const std::exception& e) {
            const std::string report = "fuzz case " + std::to_string(i) + ": " + e.what() + "\ninput: " + input;
            std::cerr << report << std::endl; // an uncaught exception only shows the message of its code
            throw utils::exception::ErrorException(utils::exception::InternalCode::Undefined, report);
        }
    }
}
