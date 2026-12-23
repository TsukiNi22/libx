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
##  @file Qr.hpp

File Description:
##  QR code of a pairing link, drawn as SVG or in a terminal
\**************************************************************/

#ifndef X_SECURITY_QR_H
    #define X_SECURITY_QR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class Qr {
    private:
        int _size = 0; // modules of a side
        std::vector<bool> _modules; // row by row, true = dark

        // ---------- Constructor --------- //
        Qr(const int size, std::vector<bool> modules): _size{size}, _modules{std::move(modules)} { /* Nothing */ };

    public:
        // ---------- Pre-Function -------- //
        _cold _nodiscard static std::optional<x::security::Qr> encode(std::string_view text); // nullopt: empty or too long
        _cold _nodiscard std::string svg(const int border = 4) const; // dark on white, one unit per module
        _cold _nodiscard std::string terminal(const int border = 2) const; // half blocks, the light modules printed (dark terminals)

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int size(void) const                      {return this->_size;};
        _nodiscard inline bool dark(const int x, const int y) const {return x >= 0 && y >= 0 && x < this->_size && y < this->_size && this->_modules[static_cast<std::size_t>(y * this->_size + x)];};
};

} // namespace end

#endif /* X_SECURITY_QR_H */
