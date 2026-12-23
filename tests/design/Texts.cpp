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
##  @file Texts.cpp

File Description:
##  Unit tests of the Texts and of the language of the system
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/Sandbox.hpp"
#include "x/design/Texts.hpp"
#include <gtest/gtest.h>

TEST(Texts, BothLanguages)
{
    x::design::Texts texts;

    EXPECT_EQ(texts.language(), x::design::Language::En);
    EXPECT_EQ(texts.get("action.cancel"), "Cancel");
    texts.setLanguage(x::design::Language::Fr);
    EXPECT_EQ(texts.get("action.cancel"), "Annuler");
}

TEST(Texts, MissingKeyIsVisible)
{
    const x::design::Texts texts;

    EXPECT_FALSE(texts.has("app.unknown"));
    EXPECT_EQ(texts.get("app.unknown"), "⟦app.unknown⟧");
}

TEST(Texts, ApplicationKeysWin)
{
    x::design::Texts texts(x::design::Language::Fr);

    texts.add("action.cancel", "Abort", "Abandonner");
    texts.load({{"app.hello", {{"en", "Hello {name}"}, {"fr", "Bonjour {name}"}}}});
    EXPECT_EQ(texts.get("action.cancel"), "Abandonner");
    EXPECT_EQ(texts.get("app.hello", {{"name", "Ada"}}), "Bonjour Ada");
}

TEST(Texts, WrongLoadAddsNothing)
{
    x::design::Texts texts;

    for (const x::app::Value& wrong: {x::app::Value::array(), x::app::Value{{"app.a", {{"en", "A"}, {"fr", "A"}}}, {"app.b", {{"en", "B"}}}}}) {
        try {
            texts.load(wrong);
            FAIL() << "Expected an exception";
        } catch (const utils::exception::IException& e) {
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
        }
    }
    EXPECT_FALSE(texts.has("app.a"));
}

TEST(Texts, Plural)
{
    x::design::Texts texts;

    EXPECT_EQ(texts.plural("table.count", 0), "0 rows");
    EXPECT_EQ(texts.plural("table.count", 1), "1 row");
    EXPECT_EQ(texts.plural("table.count", 2), "2 rows");
    texts.setLanguage(x::design::Language::Fr);
    EXPECT_EQ(texts.plural("table.count", 0), "0 ligne");
    EXPECT_EQ(texts.plural("table.count", 2), "2 lignes");
}

TEST(Texts, Fill)
{
    EXPECT_EQ(x::design::fill("{a} and {a}, {b}", {{"a", "1"}, {"b", "2"}}), "1 and 1, 2");
    EXPECT_EQ(x::design::fill("{unknown} {", {{"a", "1"}}), "{unknown} {");
    EXPECT_EQ(x::design::fill("", {}), "");
    EXPECT_EQ(x::design::fill("{a}", {{"a", "{a}"}}), "{a}");
}

TEST(Texts, ParseLanguage)
{
    EXPECT_EQ(x::design::parse_language("fr"), x::design::Language::Fr);
    EXPECT_EQ(x::design::parse_language("fr_FR.UTF-8"), x::design::Language::Fr);
    EXPECT_EQ(x::design::parse_language("FR-ca"), x::design::Language::Fr);
    EXPECT_EQ(x::design::parse_language("de_DE"), x::design::Language::En);
    EXPECT_EQ(x::design::parse_language("C", x::design::Language::Fr), x::design::Language::Fr);
}

TEST(Texts, SystemLanguage)
{
    x::testkit::Sandbox sandbox;

    sandbox.unset("LC_ALL");
    sandbox.unset("LC_MESSAGES");
    sandbox.set("LANG", "fr_FR.UTF-8");
    EXPECT_EQ(x::design::system_language(), x::design::Language::Fr);
    EXPECT_EQ(x::design::resolve_language("auto"), x::design::Language::Fr);
    EXPECT_EQ(x::design::resolve_language("en"), x::design::Language::En);
    sandbox.set("LC_ALL", "en_US.UTF-8");
    EXPECT_EQ(x::design::resolve_language(""), x::design::Language::En);
}
