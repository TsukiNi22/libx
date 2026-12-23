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
##  @file TextLog.hpp

File Description:
##  Text log of one file, rotated over its limit
\**************************************************************/

#ifndef X_APP_TEXTLOG_H
    #define X_APP_TEXTLOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <cstdint>          // std::uintmax_t
    #include <mutex>            // std::mutex

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Debug log of an application, lines "YYYY-MM-DD HH:MM:SS.mmm <text>". Over `limit` bytes the file
 * becomes <file>.1 and a new one starts. Several processes can write the same one
*/
class TextLog {
    private:
        std::filesystem::path _file;
        std::uintmax_t _limit = 4 * 1024 * 1024;
        std::mutex _lock;

    public:
        // ---------- Pre-Function -------- //
        void write(std::string_view text); // thread safe; a log that can't be written is skipped

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& file(void) const {return this->_file;};

        // ---------- Constructor --------- //
        explicit TextLog(std::filesystem::path file, const std::uintmax_t limit = 4 * 1024 * 1024);
};

} // namespace end

#endif /* X_APP_TEXTLOG_H */
