/*******************************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file IChannel.hpp

File Description:
##  Bytes to and from the browser driven
\*******************************************************************************/

#ifndef X_TESTKIT_ICHANNEL_H
    #define X_TESTKIT_ICHANNEL_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <chrono>           // std::chrono::milliseconds
    #include <span>             // std::span

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class IChannel {
    public:
        // ---------- Pre-Function -------- //
        virtual void send(std::string_view bytes) = 0; // all of them, throws Write
        _nodiscard virtual std::size_t receive(std::span<char> out, const std::chrono::milliseconds timeout) = 0; // 0: nothing yet, throws Read once closed

        // ------------ Operator ---------- //
        IChannel& operator=(const IChannel& other) = delete;
        IChannel& operator=(IChannel&& other) = delete;

        // ---------- Constructor --------- //
        IChannel() = default;
        IChannel(const IChannel& other) = delete;
        IChannel(IChannel&& other) = delete;

        // ----------- Destructor --------- //
        virtual ~IChannel() = default;
};

} // namespace end

#endif /* X_TESTKIT_ICHANNEL_H */
