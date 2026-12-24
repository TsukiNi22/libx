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
##  @file authorities.cpp

File Description:
##  Authorities of the system: the root certificates of the Windows store, OpenSSL not reading it by itself
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include "x/security/platform/authorities.hpp" // after wincrypt.h: OpenSSL removes the macros of the names they share
#include <openssl/x509.h>
#include <openssl/err.h>
#include <string_view>
#include <cstddef>
#include <vector>

// Only the roots the system lets authenticate a server
_nodiscard static bool for_servers(const PCCERT_CONTEXT certificate)
{
    DWORD size = 0;

    if (::CertGetEnhancedKeyUsage(certificate, 0, nullptr, &size) != TRUE) return ::GetLastError() == static_cast<DWORD>(CRYPT_E_NOT_FOUND);

    std::vector<BYTE> buffer(size);
    CERT_ENHKEY_USAGE* usage = reinterpret_cast<CERT_ENHKEY_USAGE*>(buffer.data());

    if (::CertGetEnhancedKeyUsage(certificate, 0, usage, &size) != TRUE) return false;
    // no identifier: good for every usage when nothing restricts it, else for none
    if (usage->cUsageIdentifier == 0) return ::GetLastError() == static_cast<DWORD>(CRYPT_E_NOT_FOUND);
    for (DWORD i = 0; i < usage->cUsageIdentifier; ++i) {
        if (std::string_view(usage->rgpszUsageIdentifier[i]) == szOID_PKIX_KP_SERVER_AUTH) return true;
    }
    return false;
}

void x::security::platform::load_authorities(SSL_CTX* context)
{
    const HCERTSTORE roots = ::CertOpenSystemStoreW(0, L"ROOT");
    X509_STORE* store = ::SSL_CTX_get_cert_store(context);
    std::size_t count = 0;

    if (!roots) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No certificate store of the system");
    for (PCCERT_CONTEXT it = ::CertEnumCertificatesInStore(roots, nullptr); it; it = ::CertEnumCertificatesInStore(roots, it)) {
        if (!for_servers(it)) continue;

        const unsigned char* der = it->pbCertEncoded;
        X509* certificate = ::d2i_X509(nullptr, &der, static_cast<long>(it->cbCertEncoded));

        if (certificate && ::X509_STORE_add_cert(store, certificate) == 1) ++count;
        ::X509_free(certificate);
    }
    (void)::CertCloseStore(roots, 0);
    ::ERR_clear_error(); // certificates OpenSSL cannot read are left out
    if (count == 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No authorities of the system");
}
