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
##  @file FakeWindows.hpp

File Description:
##  Windows kept in memory, in place of the desktop
\**************************************************************/

#ifndef X_TESTKIT_FAKEWINDOWS_H
    #define X_TESTKIT_FAKEWINDOWS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "x/desktop/window/IWindows.hpp" // x::desktop::IWindows, WindowInfo
    #include <cstdint>                       // std::uint64_t
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class FakeWindows final: public x::desktop::IWindows {
    private:
        std::vector<x::desktop::WindowInfo> _windows;
        std::uint64_t _next = 1;
        std::uint64_t _active = 0; // 0 = none

        // ---------- Pre-Function -------- //
        _nodiscard x::desktop::WindowInfo* find_(const std::uint64_t id); // nullptr = closed

    public:
        // ---------- Pre-Function -------- //
        std::uint64_t open(x::desktop::WindowInfo window); // its new id
        bool activate(const std::uint64_t id) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool close(const std::uint64_t id) override;
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override; // 1 based

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::string name(void) const override   {return "fake";};
        _nodiscard inline std::optional<std::uint64_t> focused(void) override {return this->_active == 0 ? std::nullopt : std::optional(this->_active);};
        _nodiscard inline std::uint64_t active(void) const {return this->_active;};
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override    {return this->_windows;};
};

} // namespace end

#endif /* X_TESTKIT_FAKEWINDOWS_H */
