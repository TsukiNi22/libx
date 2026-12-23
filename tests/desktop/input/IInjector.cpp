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
##  @file IInjector.cpp

File Description:
##  Unit tests of the injector factory
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/IInjector.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>

/* ------------------------------- IInjector ------------------------------- */

TEST(IInjector, NoSessionNoBackend)
{
    std::string error;
    const std::unique_ptr<x::desktop::IInjector> injector = x::desktop::create_injector({.screen = {1920, 1080}, .session = {}}, error);

    EXPECT_EQ(injector, nullptr);
    EXPECT_EQ(error, "no graphical session");
}
