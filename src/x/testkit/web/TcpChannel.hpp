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
##  @file TcpChannel.hpp

File Description:
##  The bytes of a connection to a port of this machine
\**************************************************************/

#ifndef X_TESTKIT_TCPCHANNEL_H
    #define X_TESTKIT_TCPCHANNEL_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include "x/testkit/web/IChannel.hpp" // x::testkit::IChannel
    #include <cstdint>                    // std::uint16_t

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */
class TcpChannel: public x::testkit::IChannel {
    private:
        int _fd = -1;

    public:
        // ---------- Pre-Function -------- //
        void send(std::string_view bytes) override;
        _nodiscard std::size_t receive(std::span<char> out, const std::chrono::milliseconds timeout) override;

        // ---------- Constructor --------- //
        explicit TcpChannel(const std::uint16_t port); // of 127.0.0.1, throws SocketInit

        // ----------- Destructor --------- //
        ~TcpChannel() override;
};

} // namespace end

#endif /* X_TESTKIT_TCPCHANNEL_H */
