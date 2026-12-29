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
##  @file main.cpp

File Description:
##  Smoke test of the installed package
\**************************************************************/

#include <x/testkit/desktop/FakeClipboard.hpp>
#include <x/testkit/term/FakeTerminal.hpp>
#include <x/testkit/security/checks.hpp>
#include <x/testkit/web/FakeChannel.hpp>
#include <x/testkit/suite/FakeFeed.hpp>
#include <x/app/settings/Document.hpp>
#include <x/security/crypto/hash.hpp>
#include <x/suite/status/version.hpp>
#include <x/desktop/screen/Image.hpp>
#include <x/net/http/Response.hpp>
#include <x/term/text/unicode.hpp>
#include <x/web/assets/Assets.hpp>
#include <x/testkit/net/fake.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/desktop/session.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/design/colors.hpp>
#include <web_pack/assets.hpp>
#include <x/mcp/Registry.hpp>
#include <x/version.hpp>
#ifdef CONSUMER_UI
    #include <x/testkit/ui/UiDriver.hpp>
    #include <x/ui/theme/Theme.hpp>
#endif
#include <iostream>

int main(void)
{
    const x::testkit::Sandbox sandbox;
    const x::app::Paths paths("consumer");
    x::app::Document settings(paths.config() / "settings.toml");

    settings.set("window.width", 800);
    settings.save();
    if (!settings.load() || settings.get("window.width", 0) != 800) return 1;

    // one call per section: its headers, its library and the ones it needs
    if (x::design::mode_name(x::design::Mode::Dark) != "dark") return 2;
    if (x::security::sha256("libx").size() != 32) return 3;
    if (x::term::to_utf8(U"libx") != "libx") return 4;
    if (x::net::content_type("index.html").empty()) return 5;
    if (x::suite::compare_versions("1.0", "1.0.0") != 0) return 6;
    if (x::mcp::Registry().remove("nothing")) return 7;
    static_cast<void>(x::desktop::current_session());
    // the picture libraries of the system: the ones of two distributions do not have the same ABI
    const x::desktop::Image picture{2, 2, std::vector<std::uint8_t>(16, 128)};
    if (x::desktop::png(picture).empty() || x::desktop::jpeg(picture).empty()) return 9;

    // the files of web/, packed by x_web_pack(), and the theme of libx
    x::web::Assets assets;
    assets.add(x::web::app::assets());
    assets.addLibrary();
    if (!assets.find("/index.html") || !assets.find("/x/x.css")) return 8;

    std::cout << "libx " << x::version << ": " << settings.file().string() << std::endl;
    return 0;
}
