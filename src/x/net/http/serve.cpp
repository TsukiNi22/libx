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
##  @file serve.cpp

File Description:
##  Serving until the program is asked to stop
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/process/stop.hpp"
#include "x/net/http/serve.hpp"
#include <utility>

_cold void x::net::serve_until_signal(x::net::Loop& loop, x::net::Server& server, const x::net::ServerOptions& options,
    const std::function<void(void)>& started, std::shared_ptr<x::security::Context> tls,
    const std::function<void(void)>& tick, const std::chrono::milliseconds period)
{
    server.listen(options, std::move(tls));
    x::app::catch_stop();
    loop.start();
    if (started) started();
    while (!x::app::wait_stop(period)) {
        if (tick) tick();
    }
    server.stop();
    loop.stop();
}
