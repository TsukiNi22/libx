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
##  @file AuditLog.hpp

File Description:
##  Audit log: one JSON line per event, a file per day
\**************************************************************/

#ifndef X_APP_AUDITLOG_H
    #define X_APP_AUDITLOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../settings/access.hpp"   // x::app::Value
    #include <string_view>              // std::string_view
    #include <filesystem>               // std::filesystem::path
    #include <functional>               // std::function
    #include <fstream>                  // std::ofstream
    #include <string>                   // std::string
    #include <vector>                   // std::vector
    #include <deque>                    // std::deque
    #include <mutex>                    // std::mutex

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Level {
    Info,
    Warn,
    Alert, // to show to the user
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Who did what: one JSON object per line in <folder>/<prefix>-YYYY-MM-DD.jsonl (0600), append only
 * Keys: ts (ms since the epoch), level, cat, session, msg, then the ones of `data`
*/
class AuditLog {
    private:
        std::filesystem::path _folder;
        std::string _prefix;
        std::size_t _keep = 2000; // entries kept in memory
        mutable std::mutex _lock;
        std::ofstream _stream;
        std::filesystem::path _open; // file of the stream
        std::deque<x::app::Value> _recent;
        std::function<void(const x::app::Value&)> _listener;

    public:
        // ---------- Pre-Function -------- //
        /* entries: thread safe */
        x::app::Value write(const x::app::Level level, std::string_view category, std::string_view session,
            std::string_view message, const x::app::Value& data = x::app::Value::object());
        _nodiscard std::vector<x::app::Value> recent(const std::size_t count = 500) const; // oldest first, of this run

        /* getter */
        _nodiscard std::filesystem::path file(void) const; // of today

        /* setter */
        void setListener(std::function<void(const x::app::Value&)> listener); // called after each entry, on its thread

        // ---------- Constructor --------- //
        explicit AuditLog(std::filesystem::path folder, std::string prefix = "audit", const std::size_t keep = 2000);
};

} // namespace end

#endif /* X_APP_AUDITLOG_H */
