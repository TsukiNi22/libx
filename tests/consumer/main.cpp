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

#include <x/app/settings/Document.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/testkit/Sandbox.hpp>
#include <x/version.hpp>
#include <iostream>

int main(void)
{
    const x::testkit::Sandbox sandbox;
    const x::app::Paths paths("consumer");
    x::app::Document settings(paths.config() / "settings.toml");

    settings.set("window.width", 800);
    settings.save();
    if (!settings.load() || settings.get("window.width", 0) != 800) return 1;

    std::cout << "libx " << x::version << ": " << settings.file().string() << std::endl;
    return 0;
}
