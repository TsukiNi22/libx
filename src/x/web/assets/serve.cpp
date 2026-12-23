//@desc: Assets::answer() turned into an answer of x::net

#define _Attribute
#include <utils/utils.hpp>
#include "x/web/assets/serve.hpp"

x::net::Response x::web::respond(const x::web::Assets& assets, const x::net::Request& request)
{
    return assets.answer(request.method, request.path, request.header("if-none-match"));
}

void x::web::serve(x::net::Server& server, const x::web::Assets& assets)
{
    server.fallback([&assets](const x::net::Request& request) {return x::web::respond(assets, request);});
}
