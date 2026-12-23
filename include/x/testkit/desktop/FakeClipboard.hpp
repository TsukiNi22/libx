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
##  @file FakeClipboard.hpp

File Description:
##  Clipboard kept in memory, a copy of the user played by the test
\**************************************************************/

#ifndef X_TESTKIT_FAKECLIPBOARD_H
    #define X_TESTKIT_FAKECLIPBOARD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "x/desktop/clipboard/IClipboard.hpp" // x::desktop::IClipboard, Clip
    #include <string_view>                        // std::string_view
    #include <functional>                         // std::function
    #include <string>                             // std::string
    #include <vector>                             // std::vector
    #include <map>                                // std::map

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class FakeClipboard final: public x::desktop::IClipboard {
    private:
        std::map<std::string, std::string, std::less<>> _data; // <MIME type, bytes>
        std::function<void(const std::string&)> _changed;

    public:
        // ---------- Pre-Function -------- //
        void copy(const std::map<std::string, std::string>& formats); // by another program: the watcher is told its text
        _nodiscard std::vector<std::string> types(void) override;
        _nodiscard x::desktop::Clip read(std::string_view type, const std::size_t limit) override;
        bool write(std::string_view text) override; // the watcher is not told

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::string name(void) const override                     {return "fake";};
        void watch(std::function<void(const std::string&)> changed) override {this->_changed = std::move(changed);};
};

} // namespace end

#endif /* X_TESTKIT_FAKECLIPBOARD_H */
