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
##  @file payment.cpp

File Description:
##  Signs that a page or a window asks for money
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/app/settings/Document.hpp"
#include "x/eyes/guard/payment.hpp"
#include "x/eyes/guard/host.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <cctype>
#include <regex>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_NAME_LIMIT 500 // of a name read for an amount
#define X_EYES_BUTTON_LIMIT 60 // a longer name is a sentence, not a button to pay
#define X_EYES_NEAR 15 // elements around the button where its amount is looked for
#define X_EYES_NUMBER "[0-9]+(?:[ .,'][0-9]{3})*(?:[.,][0-9]{1,2})?"
#define X_EYES_MONEY "(€|\\$|£|¥|CHF|EUR|USD|GBP|CAD|AUD|JPY)"

//----------------------------------------------------------------//
/* DATA */
static const std::vector<std::string> HOSTS = {
    "paypal.com", "checkout.stripe.com", "js.stripe.com", "buy.stripe.com", "braintreegateway.com", "braintree-api.com", "adyen.com",
    "checkout.com", "pay.google.com", "klarna.com", "mollie.com", "worldline.com", "ogone.com", "payzen.eu", "systempay.fr",
    "paybox.com", "payplug.com", "squareup.com", "sumup.com", "payments.amazon.com",
};

static const std::vector<std::string> WORDS = {
    // en
    "pay", "pay now", "place order", "place your order", "buy", "buy now", "order now", "complete purchase", "complete order",
    "confirm order", "confirm purchase", "donate",
    // fr
    "payer", "commander", "passer commande", "passer la commande", "acheter", "confirmer la commande", "valider la commande", "régler",
    // de
    "bezahlen", "kaufen", "bestellen", "zahlungspflichtig bestellen", "kostenpflichtig bestellen",
    // es
    "pagar", "comprar", "realizar pedido", "confirmar pedido",
    // it
    "paga", "acquista", "ordina ora", "conferma ordine", "completa ordine",
};

static const std::vector<std::string> CARDS = {
    "card number", "cardnumber", "credit card", "debit card", "cvc", "cvv", "numéro de carte", "numéro de la carte", "cryptogramme",
    "kartennummer", "número de tarjeta", "numero di carta", "numero della carta", "mm / yy", "mm/yy", "mm / aa", "mm/aa",
};

// Which look like a word to pay
static const std::vector<std::string> FRIENDS = {
    "pay attention", "pay respect", "pay a visit", "buy me a coffee",
};

static const std::vector<std::string> TOTALS = {
    "total", "montant", "gesamt", "summe", "importe", "totale", "amount due", "à payer",
};

// Bounded, the spaces that do not break made ordinary ones
_nodiscard static std::string spaced(std::string_view text)
{
    std::string result{text.substr(0, X_EYES_NAME_LIMIT)};

    for (const std::string_view space: {"\xC2\xA0", "\xE2\x80\xAF", "\xE2\x80\x89"}) {
        for (std::size_t found = result.find(space); found != std::string::npos; found = result.find(space, found)) {
            result.replace(found, space.size(), " ");
        }
    }
    return result;
}

_nodiscard static std::string plain(std::string_view text)
{
    return x::app::lower(spaced(text));
}

// As whole words: a letter, accented ones included, on neither side
_nodiscard static bool holds(const std::string& text, const std::vector<std::string>& words)
{
    // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
    const auto letter = [&text](const std::size_t index) {
        const unsigned char character = static_cast<unsigned char>(text[index]);

        return character >= 0x80 || std::isalnum(character) != 0;
    };

    for (const std::string& word: words) {
        const std::string wanted = plain(word);

        if (wanted.empty()) continue;
        for (std::size_t found = text.find(wanted); found != std::string::npos; found = text.find(wanted, found + 1)) {
            const std::size_t end = found + wanted.size();

            if ((found == 0 || !letter(found - 1)) && (end == text.size() || !letter(end))) return true;
        }
    }
    return false;
}

struct Amount {
    std::string written;
    std::string currency;
};

_nodiscard static std::optional<Amount> amount_of(const std::string& name)
{
    static const std::regex pattern{X_EYES_MONEY " ?" X_EYES_NUMBER "|" X_EYES_NUMBER " ?" X_EYES_MONEY, std::regex::icase};
    const std::string text = spaced(name);
    std::smatch found;

    if (!std::regex_search(text, found, pattern)) return std::nullopt;

    const std::string money = found[1].matched ? found[1].str() : found[2].str();
    std::string currency = money == "€" ? "EUR" : money == "$" ? "USD" : money == "£" ? "GBP" : money == "¥" ? "JPY" : money;

    for (char& letter: currency) letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return Amount{found.str(), currency};
}

// The amount of the button, else the closest one around it, a total before any other
_nodiscard static std::optional<Amount> amount_near(const std::vector<x::desktop::Element>& elements, const std::optional<std::size_t> button)
{
    std::optional<Amount> best;
    std::size_t score = 0;

    if (button) {
        if (std::optional<Amount> own = amount_of(elements[*button].name)) return own;
    }
    for (std::size_t i = 0; i < elements.size(); i++) {
        const std::size_t distance = !button ? 0 : (i > *button ? i - *button : *button - i);
        const std::string whole = elements[i].name + " " + elements[i].value;
        const std::optional<Amount> found = amount_of(whole);
        const bool total = holds(plain(whole), TOTALS) || (i > 0 && holds(plain(elements[i - 1].name), TOTALS));

        if (!found || (distance > X_EYES_NEAR && !total) || (!button && !total)) continue;

        const std::size_t value = distance + (total ? 0 : 100000);

        if (!best || value < score) {
            best = found;
            score = value;
        }
    }
    return best;
}

_nodiscard static x::eyes::PaymentSigns signs(const std::vector<x::desktop::Element>& elements, const x::eyes::PaymentData& data,
    std::string_view url)
{
    x::eyes::PaymentSigns result;
    std::optional<std::size_t> button;
    // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
    const auto known = [&data](std::string_view address) {
        const std::string host = x::eyes::url_host(address);

        return std::any_of(data.hosts.begin(), data.hosts.end(), [&host](const std::string& domain) {return x::eyes::host_within(host, domain);});
    };

    result.knownHost = known(url);
    for (std::size_t i = 0; i < elements.size(); i++) {
        const x::desktop::Element& element = elements[i];
        const std::string name = plain(element.name);

        if (element.role == "frame" && known(element.value)) result.knownHost = true;
        if ((element.role == "textbox" || element.role == "combobox" || element.role == "spinbutton" || element.role == "frame")
            && holds(name, data.cards)) result.cardField = true;
        // The last one: the button to pay closes the page
        if (element.role == "button" && name.size() <= X_EYES_BUTTON_LIMIT && holds(name, data.words) && !holds(name, FRIENDS)) button = i;
    }
    result.payButton = button.has_value();
    if (const std::optional<Amount> amount = amount_near(elements, button)) {
        result.amount = amount->written;
        result.currency = amount->currency;
    }

    result.confidence = (result.cardField ? 0.6 : 0.0) + (result.knownHost ? 0.35 : 0.0) + (result.payButton ? 0.45 : 0.0)
        + (result.amount && (result.payButton || result.cardField) ? 0.3 : 0.0);
    result.confidence = std::min(result.confidence, 1.0);
    return result;
}

x::eyes::PaymentData x::eyes::payment_data(const std::filesystem::path& file)
{
    x::eyes::PaymentData data{HOSTS, WORDS, CARDS};

    if (file.empty()) return data;
    try {
        const std::optional<std::string> content = x::app::read_file(file, 1024 * 1024);

        if (!content) return data;

        const x::app::Value document = x::app::Value::parse(*content, nullptr, false);

        if (!document.is_object()) return data;

        // A list left out or empty keeps the built-in one
        // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
        const auto take = [&document](const char* key, std::vector<std::string>& into) {
            std::vector<std::string> list;
            const auto found = document.find(key);

            if (found == document.end() || !found->is_array()) return;
            for (const x::app::Value& one: *found) {
                if (one.is_string() && !one.get_ref<const std::string&>().empty()) list.push_back(one.get<std::string>());
            }
            if (!list.empty()) into = std::move(list);
        };

        take("hosts", data.hosts);
        take("words", data.words);
        take("cards", data.cards);
    } catch (const utils::exception::IException&) {
        // unreadable: the built-in lists
    }
    return data;
}

// xstyle: ignore-next 1 CPP-SINGLE-STATEMENT (what it uses is private to this file)
x::eyes::PaymentSigns x::eyes::payment_signs(const x::eyes::PageText& page, const x::eyes::PaymentData& data)
{
    return signs(page.elements, data, page.url);
}

// xstyle: ignore-next 1 CPP-SINGLE-STATEMENT (what it uses is private to this file)
x::eyes::PaymentSigns x::eyes::payment_signs(const std::vector<x::desktop::Element>& window, const x::eyes::PaymentData& data)
{
    return signs(window, data, "");
}
