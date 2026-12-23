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
##  QR code of a pairing link, drawn as SVG or in a terminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/qrcodegen/qrcodegen.hpp"
#include "x/security/pairing/Qr.hpp"
#include <algorithm>
#include <stdexcept>

_cold _nodiscard std::optional<x::security::Qr> x::security::Qr::encode(std::string_view text)
{
    // A QR code holds 2953 bytes at most, and the encoder reads a C string
    if (text.empty() || text.size() > 2953 || text.find('\0') != std::string_view::npos) return std::nullopt;

    try {
        const qrcodegen::QrCode code = qrcodegen::QrCode::encodeText(std::string(text).c_str(), qrcodegen::QrCode::Ecc::MEDIUM);
        const int size = code.getSize();
        std::vector<bool> modules;

        modules.reserve(static_cast<std::size_t>(size) * static_cast<std::size_t>(size));
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) modules.push_back(code.getModule(x, y));
        return x::security::Qr(size, std::move(modules));
    } catch (const std::length_error&) {
        return std::nullopt; // too long for this error correction
    }
}

_cold _nodiscard std::string x::security::Qr::svg(const int border) const
{
    const int margin = std::max(border, 0);
    const std::string side = std::to_string(this->_size + 2 * margin);
    std::string svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " + side + " " + side + "\" shape-rendering=\"crispEdges\">"
        "<rect width=\"100%\" height=\"100%\" fill=\"#fff\"/><path fill=\"#000\" d=\"";

    for (int y = 0; y < this->_size; ++y)
        for (int x = 0; x < this->_size; ++x)
            if (this->dark(x, y)) svg += "M" + std::to_string(x + margin) + " " + std::to_string(y + margin) + "h1v1h-1z";
    return svg + "\"/></svg>\n";
}

_cold _nodiscard std::string x::security::Qr::terminal(const int border) const
{
    const int margin = std::max(border, 0);
    std::string text;

    // Two rows of modules per line: the light ones are printed, the dark ones are the background
    for (int y = -margin; y < this->_size + margin; y += 2) {
        for (int x = -margin; x < this->_size + margin; ++x) {
            const bool top = !this->dark(x, y);
            const bool bottom = !this->dark(x, y + 1);

            if (top && bottom) text += "█";
            else if (top) text += "▀";
            else if (bottom) text += "▄";
            else text += " ";
        }
        text += '\n';
    }
    return text;
}
