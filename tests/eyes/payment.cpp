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
##  Unit tests of the payment signs
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/eyes/guard/payment.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- payment_signs ------------------------------- */

_nodiscard static x::desktop::Element element(const std::string& role, const std::string& name, const std::string& value = "")
{
    x::desktop::Element element;

    element.role = role;
    element.name = name;
    element.value = value;
    return element;
}

_nodiscard static x::eyes::PaymentSigns signs(const std::string& url, const std::vector<x::desktop::Element>& elements)
{
    x::eyes::PageText page;

    page.url = url;
    page.elements = elements;
    return x::eyes::payment_signs(page);
}

TEST(payment, PaymentPage)
{
    const x::eyes::PaymentSigns result = signs("https://www.paypal.com/checkoutnow?token=1", {
        element("text", "Order total: $23.99"),
        element("button", "Pay now"),
    });

    EXPECT_TRUE(result.knownHost);
    EXPECT_TRUE(result.payButton);
    EXPECT_FALSE(result.cardField);
    EXPECT_EQ(result.amount, "$23.99");
    EXPECT_EQ(result.currency, "USD");
    EXPECT_GT(result.confidence, 0.7);
    EXPECT_LE(result.confidence, 1.0);
}

TEST(payment, CardFrameOfAShop)
{
    const x::eyes::PaymentSigns result = signs("https://shop.example.org/cart", {
        element("frame", "Secure card frame", "https://js.stripe.com/v3"),
        element("textbox", "Card number"),
        element("button", "Pay €42.50"),
    });

    EXPECT_TRUE(result.knownHost);
    EXPECT_TRUE(result.cardField);
    EXPECT_TRUE(result.payButton);
    EXPECT_EQ(result.amount, "€42.50");
    EXPECT_EQ(result.currency, "EUR");
    EXPECT_DOUBLE_EQ(result.confidence, 1.0);
}

TEST(payment, FrenchWindowWithSpacesThatDoNotBreak)
{
    const x::eyes::PaymentSigns result = x::eyes::payment_signs(std::vector<x::desktop::Element>{
        element("text", "Montant total : 1\xC2\xA0""234,50\xC2\xA0€"),
        element("button", "Payer"),
    });

    EXPECT_TRUE(result.payButton);
    EXPECT_EQ(result.amount, "1 234,50 €");
    EXPECT_EQ(result.currency, "EUR");
    EXPECT_GT(result.confidence, 0.7);
}

TEST(payment, PagesThatAskNoMoney)
{
    const x::eyes::PaymentSigns bank = signs("https://bank.example.org/accounts", {
        element("text", "Balance $1,000.00"),
        element("textbox", "Search"),
        element("button", "Pay attention to fraud"),
    });
    const x::eyes::PaymentSigns invoice = signs("https://example.org/invoice", {
        element("text", "Invoice total 120.00 EUR"),
        element("link", "Download"),
    });

    EXPECT_FALSE(bank.payButton);
    EXPECT_DOUBLE_EQ(bank.confidence, 0.0);
    EXPECT_EQ(invoice.currency, "EUR");
    EXPECT_DOUBLE_EQ(invoice.confidence, 0.0); // an amount alone asks nothing
    EXPECT_DOUBLE_EQ(x::eyes::payment_signs(std::vector<x::desktop::Element>{}).confidence, 0.0);
}

TEST(payment, LookAlikeHost)
{
    EXPECT_FALSE(signs("https://evil-paypal.com/", {}).knownHost);
    EXPECT_FALSE(signs("https://paypal.com.example.org/", {}).knownHost);
    EXPECT_FALSE(signs("https://example.org/?to=paypal.com", {}).knownHost);
    EXPECT_TRUE(signs("https://PayPal.com:443/", {}).knownHost);
}

TEST(payment, Data)
{
    x::testkit::Sandbox sandbox;

    x::app::write_file(sandbox.path("data.json"), R"({"hosts": ["pay.example.org"], "words": []})");
    x::app::write_file(sandbox.path("broken.json"), "not json");

    const x::eyes::PaymentData data = x::eyes::payment_data(sandbox.path("data.json"));
    const x::eyes::PaymentData built = x::eyes::payment_data();

    EXPECT_EQ(data.hosts, std::vector<std::string>{"pay.example.org"});
    EXPECT_EQ(data.words, built.words);
    EXPECT_EQ(data.cards, built.cards);
    EXPECT_EQ(x::eyes::payment_data(sandbox.path("broken.json")).hosts, built.hosts);
    EXPECT_EQ(x::eyes::payment_data(sandbox.path("none.json")).hosts, built.hosts);
}
