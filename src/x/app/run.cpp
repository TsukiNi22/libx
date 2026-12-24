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
##  @file run.cpp

File Description:
##  The body of main(): an error of libutils printed, its exit code given
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/run.hpp"
#include <exception>
#include <iostream>

// "name: message", then what the thrower added to it
static void report(std::string_view name, const utils::exception::IException& error) noexcept
{
    const std::string_view info = error.info();

    std::cerr << name << ": " << error.what();
    if (!info.empty() && info != "[None]") std::cerr << ": " << info; // "[None]": nothing added
    std::cerr << std::endl;
}

//----------------------------------------------------------------//
/* FUNCTION */
int x::app::run_main(std::string_view name, const std::function<int(void)>& body) noexcept
{
    try {
        return body();
    } catch (const utils::exception::IException& e) {
        if (e.isNone() && e.getCode() == utils::exception::InternalCode::Exit) return OK; // asked to end: no error
        report(name, e);
    } catch (const std::exception& e) {
        std::cerr << name << ": " << e.what() << std::endl;
    } catch (...) {
        std::cerr << name << ": unknown error" << std::endl;
    }
    return KO;
}
