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
##  @file lock.cpp

File Description:
##  Locked screen of macOS: not told
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/watch/LockWatch.hpp"

// It needs the frameworks of Apple: nothing is told
struct x::app::LockWatch::Impl {};

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<bool> x::app::LockWatch::locked(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::nullopt;
}

x::app::LockWatch::LockWatch(std::function<void(bool)>)
: _impl{std::make_unique<Impl>()}
{}

x::app::LockWatch::~LockWatch() = default;
