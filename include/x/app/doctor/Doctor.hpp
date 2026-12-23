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
##  @file Doctor.hpp

File Description:
##  Report of the dependencies and backends of an application
\**************************************************************/

#ifndef X_APP_DOCTOR_H
    #define X_APP_DOCTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../settings/access.hpp"   // x::app::Value
    #include <string_view>              // std::string_view
    #include <filesystem>               // std::filesystem::path
    #include <functional>               // std::function
    #include <optional>                 // std::optional
    #include <utility>                  // std::pair
    #include <string>                   // std::string
    #include <vector>                   // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Health {
    Ok,
    Warning, // works with less
    Failure,
};

//----------------------------------------------------------------//
/* STRUCT */
struct CheckResult {
    x::app::Health health = x::app::Health::Ok;
    std::string detail; // what was found
    std::string hint; // what to do, empty: nothing
};

struct Finding {
    std::string name;
    x::app::CheckResult result;
};

//----------------------------------------------------------------//
/* CLASS */

// The --doctor report of an application: its dependencies and backends
class Doctor {
    private:
        std::vector<std::pair<std::string, std::function<x::app::CheckResult(void)>>> _probes; // <name, probe>

    public:
        // ---------- Pre-Function -------- //
        x::app::Doctor& add(std::string name, std::function<x::app::CheckResult(void)> probe);
        _nodiscard std::vector<x::app::Finding> run(void) const; // a probe that throws is a Failure
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::optional<std::filesystem::path> find_program(std::string_view name); // in the PATH

/* report */
_nodiscard bool healthy(const std::vector<x::app::Finding>& findings); // no Failure
_nodiscard std::string report_text(const std::vector<x::app::Finding>& findings);
_nodiscard x::app::Value report_json(const std::vector<x::app::Finding>& findings);

} // namespace end

#endif /* X_APP_DOCTOR_H */
