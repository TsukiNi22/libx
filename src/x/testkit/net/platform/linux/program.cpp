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
##  @file program.cpp

File Description:
##  Fake program of a test, as a shell script
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/net/fake.hpp"
#include <cstdlib>
#include <fstream>

void x::testkit::fake_program(x::testkit::Sandbox& sandbox, const std::string& name, const std::string& script)
{
    const std::filesystem::path folder = sandbox.path("bin");
    const std::filesystem::path program = folder / name;

    std::filesystem::create_directories(folder);
    {
        std::ofstream file(program, std::ios::trunc);

        file << "#!/bin/sh\n" << script << '\n';
        if (!file) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Cannot write " + program.string());
    }
    std::filesystem::permissions(program, std::filesystem::perms::owner_all);

    const char* path = std::getenv("PATH");
    const std::string current = path ? path : "/usr/bin:/bin";

    if (!current.starts_with(folder.string() + ":")) sandbox.set("PATH", folder.string() + ":" + current);
}
