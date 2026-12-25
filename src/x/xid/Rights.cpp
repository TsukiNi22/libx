/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Rights.cpp

File Description:
##  Rights declared by the applications
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/paths/files.hpp"
#include "x/xid/Identity.hpp"
#include "x/xid/Rights.hpp"
#include "x/xid/lists.hpp"
#include "common.hpp"
#include <map>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_RIGHTS_MAX (256 * 1024) // bytes of the file

// {"<app>": {"<scope>": "<label>"}}
_nodiscard static x::app::Value read_rights(const std::filesystem::path& home)
{
    const std::optional<std::string> text = x::app::read_file(home / "rights.json", X_XID_RIGHTS_MAX);
    std::optional<x::app::Value> value = text ? x::xid::detail::parse_object(*text, X_XID_RIGHTS_MAX) : std::nullopt;

    return value ? *value : x::app::Value::object();
}

_nodiscard static bool of_application(std::string_view app, std::string_view scope)
{
    return x::xid::valid_scope(scope) && scope.size() > app.size() && scope.starts_with(app) && scope[app.size()] == ':';
}

void x::xid::Rights::declare(std::string_view app, const std::vector<x::xid::Right>& rights)
{
    if (app == "xid" || !x::xid::valid_app_name(app) || rights.size() > X_XID_SCOPES_MAX) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not the rights of an application");
    }

    x::app::Value declared = x::app::Value::object();

    for (const x::xid::Right& right: rights) {
        if (!of_application(app, right.scope)) {
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not a right of this application");
        }
        declared[right.scope] = x::xid::clean_name(right.label);
    }

    const x::xid::detail::FolderLock lock(this->_home);
    x::app::Value all = read_rights(this->_home);
    const std::string key(app);

    // Said at each start: nothing is written when nothing changed
    if (declared.empty() ? !all.contains(key) : all.contains(key) && all[key] == declared) return;
    if (declared.empty()) {
        all.erase(key);
    } else {
        all[key] = std::move(declared);
    }
    x::app::write_file(this->_home / "rights.json", all.dump(-1, ' ', false, x::app::Value::error_handler_t::replace), x::app::Access::Private);
}

_nodiscard std::vector<x::xid::Right> x::xid::Rights::list(void) const
{
    const x::xid::detail::FolderLock lock(this->_home);
    const x::app::Value all = read_rights(this->_home);
    std::map<std::string, std::string> found;

    // Checked again: the file is shared by every application
    for (const auto& [app, held]: all.items()) {
        if (app == "xid" || !held.is_object()) continue;
        for (const auto& [scope, label]: held.items()) {
            if (of_application(app, scope) && label.is_string()) found.emplace(scope, x::xid::clean_name(label.get<std::string>()));
        }
    }

    std::vector<x::xid::Right> rights;

    for (const auto& [scope, label]: found) rights.push_back({scope, label});
    return rights;
}
