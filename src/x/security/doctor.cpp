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
##  @file doctor.cpp

File Description:
##  Checks of x::security in the --doctor report
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/SecretStore.hpp"
#include "x/security/platform/system.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/security/tls/Context.hpp"
#include "x/security/doctor.hpp"

_cold void x::security::add_checks(x::app::Doctor& doctor)
{
    doctor.add("tls", [] {
        const bool pq = x::security::pq_available();

        return x::app::CheckResult{pq ? x::app::Health::Ok : x::app::Health::Warning, x::security::tls_summary(), pq ? "" : "Update OpenSSL to 3.5 or later for post-quantum TLS"};
    });
    doctor.add("argon2id", [] {
        const bool available = x::security::argon2id_available();

        return x::app::CheckResult{available ? x::app::Health::Ok : x::app::Health::Failure, available ? "available" : "missing", available ? "" : "Pairing needs OpenSSL 3.2 or later"};
    });
    doctor.add("secrets", [] {
        if (x::security::keyring_available()) return x::app::CheckResult{x::app::Health::Ok, "keyring of the system", ""};
        if (x::security::platform::protects()) return x::app::CheckResult{x::app::Health::Ok, "file encrypted for the user", ""};
        return x::app::CheckResult{x::app::Health::Warning, "private file (0600)", "Install secret-tool (libsecret) to use the keyring"};
    });
}
