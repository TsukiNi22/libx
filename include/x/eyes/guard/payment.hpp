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
##  @file payment.hpp

File Description:
##  Is this a place where money is paid? (no network)
\**************************************************************/

#ifndef X_EYES_PAYMENT_H
    #define X_EYES_PAYMENT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include <x/eyes/browser/Browser.hpp> // x::eyes::PageText
    #include <filesystem>                 // std::filesystem::path
    #include <optional>                   // std::optional
    #include <string>                     // std::string
    #include <vector>                     // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct PaymentSigns {
    bool cardField = false;
    bool knownHost = false;
    bool payButton = false;
    std::optional<std::string> amount; // the one by the button, as written
    std::optional<std::string> currency; // "EUR", "USD", "GBP"...
    double confidence = 0; // 0 to 1; unsure (0.3 to 0.7): ask the user
};

struct PaymentData {
    std::vector<std::string> hosts; // payment pages and frames, a subdomain matches
    std::vector<std::string> words; // of a pay or order button: en, fr, de, es, it
    std::vector<std::string> cards; // of a card field
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::eyes::PaymentData payment_data(const std::filesystem::path& file = {}); // JSON, empty or unreadable: the built-in lists
_nodiscard x::eyes::PaymentSigns payment_signs(const x::eyes::PageText& page, const x::eyes::PaymentData& data = x::eyes::payment_data());
_nodiscard x::eyes::PaymentSigns payment_signs(const std::vector<x::desktop::Element>& window, const x::eyes::PaymentData& data = x::eyes::payment_data());

} // namespace end

#endif /* X_EYES_PAYMENT_H */
