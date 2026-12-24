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
##  @file main.cpp

File Description:
##  Program of the CI for the Windows installer: --version, --help, a window which stays (--gui), a file check (--check)
\**************************************************************/

/* INCLUDE */
#include <string_view>  // std::string_view
#include <filesystem>   // std::filesystem::exists
#include <iostream>     // std::cout
#include <chrono>       // the fake window
#include <thread>       // std::this_thread::sleep_for

/* MAIN */
int main(const int argc, const char* const argv[])
{
    const std::string_view command = argc > 1 ? argv[1] : "--help"; // xstyle: ignore LU-ARGS (the CI builds it alone, without libutils)

    if (command == "--version") {
        std::cout << "x-demo 1.0.0" << std::endl;
        return 0;
    }
    if (command == "--help") {
        std::cout << "usage: x-demo [--version|--help|--gui|--check <file>]" << std::endl;
        return 0;
    }
    if (command == "--gui") { // stays until the check stops it
        std::this_thread::sleep_for(std::chrono::seconds(60));
        return 0;
    }
    if (command == "--check" && argc > 2)
        return std::filesystem::exists(argv[2]) ? 0 : 1;
    return 1;
}
