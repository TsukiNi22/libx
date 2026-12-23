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
##  @file FakeElevation.cpp

File Description:
##  sudo and pkexec of the tests
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/FakeElevation.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>
#include <cstdlib>
#include <sstream>

// The scripts find their folder by $0: no path of the test is written in them
static std::string script(const std::string_view tool, const std::string_view refusal)
{
    return std::string("#!/bin/sh\nfolder=\"${0%/*}\"\necho \"") + std::string(tool) + " $*\" >> \"$folder/calls\"\n"
        + "if [ -e \"$folder/refuse\" ]; then " + std::string(refusal) + "; fi\n"
        + "while [ \"$1\" = -A ] || [ \"$1\" = -n ] || [ \"$1\" = -- ]; do shift; done\nexec \"$@\"\n";
}

x::testkit::FakeElevation::FakeElevation(x::testkit::Sandbox& sandbox)
: _folder{sandbox.path("elevation")}
{
    const std::pair<std::string_view, std::string_view> tools[] = {
        {"sudo", "echo \"sudo: no password was provided\" >&2; exit 1"},
        {"pkexec", "echo \"Request dismissed\" >&2; exit 126"},
    };
    const char* path = std::getenv("PATH");

    for (const auto &[tool, refusal]: tools) {
        const std::filesystem::path file = this->_folder / tool;
        x::app::write_file(file, script(tool, refusal));
        std::filesystem::permissions(file, std::filesystem::perms::owner_exec, std::filesystem::perm_options::add);
    }
    sandbox.set("PATH", this->_folder.string() + ":" + (path != nullptr ? path : ""));
}

void x::testkit::FakeElevation::refuse(const bool refused) const
{
    std::error_code error;

    if (refused)
        x::app::write_file(this->_folder / "refuse", "");
    else
        (void)std::filesystem::remove(this->_folder / "refuse", error);
}

std::vector<std::string> x::testkit::FakeElevation::calls(void) const
{
    std::istringstream stream(x::app::read_file(this->_folder / "calls").value_or(""));
    std::vector<std::string> calls;
    std::string line;

    while (std::getline(stream, line))
        calls.push_back(line);
    return calls;
}
