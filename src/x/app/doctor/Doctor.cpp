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
##  @file Doctor.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/doctor/Doctor.hpp"
#include <algorithm>
#include <exception>
#include <format>

static std::string_view name_of(const x::app::Health health)
{
    switch (health) {
        case x::app::Health::Ok:      return "ok";
        case x::app::Health::Warning: return "warning";
        default:                      return "failure";
    }
}

x::app::Doctor& x::app::Doctor::add(std::string name, std::function<x::app::CheckResult(void)> probe)
{
    this->_probes.emplace_back(std::move(name), std::move(probe));
    return *this;
}

std::vector<x::app::Finding> x::app::Doctor::run(void) const
{
    std::vector<x::app::Finding> findings;

    for (const auto &[name, probe]: this->_probes) {
        try {
            findings.push_back({name, probe()});
        } catch (const std::exception& e) {
            findings.push_back({name, {x::app::Health::Failure, e.what(), ""}});
        }
    }
    return findings;
}

bool x::app::healthy(const std::vector<x::app::Finding>& findings)
{
    return std::ranges::none_of(findings, [](const x::app::Finding& f) {return f.result.health == x::app::Health::Failure;});
}

std::string x::app::report_text(const std::vector<x::app::Finding>& findings)
{
    std::string text;
    std::size_t width = 0;

    for (const x::app::Finding& f: findings)
        width = std::max(width, f.name.size());
    for (const x::app::Finding& f: findings) {
        text += std::format("{:<7}  {:<{}}  {}\n", name_of(f.result.health), f.name, width, f.result.detail);
        if (!f.result.hint.empty()) text += std::format("{:<7}  {:<{}}  -> {}\n", "", "", width, f.result.hint);
    }
    return text;
}

x::app::Value x::app::report_json(const std::vector<x::app::Finding>& findings)
{
    x::app::Value checks = x::app::Value::array();

    for (const x::app::Finding& f: findings)
        checks.push_back({{"name", f.name}, {"health", name_of(f.result.health)}, {"detail", f.result.detail}, {"hint", f.result.hint}});
    return {{"healthy", x::app::healthy(findings)}, {"checks", checks}};
}
