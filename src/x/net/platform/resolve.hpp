/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file resolve.hpp

File Description:
##  Name looked up beside the caller
\**************************************************************/

#ifndef X_NET_PLATFORM_RESOLVE_H
    #define X_NET_PLATFORM_RESOLVE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <optional>         // std::optional
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::net::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The IPv4 addresses of a name ("pc.local"), asked without blocking: a resolver may take seconds
class NameProbe {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        bool start(const std::string& name); // false: already asking, or it cannot be asked
        _nodiscard std::optional<std::vector<std::string>> poll(void); // nullopt: no answer yet, empty: unknown
        void stop(void);

        // ------------ Operator ---------- //
        NameProbe& operator=(const NameProbe&) = delete;

        // ---------- Constructor --------- //
        NameProbe(void);
        NameProbe(const NameProbe&) = delete;

        // ----------- Destructor --------- //
        ~NameProbe();
};

} // namespace end

#endif /* X_NET_PLATFORM_RESOLVE_H */
