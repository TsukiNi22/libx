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
##  @file filter.cpp

File Description:
##  Unit tests of what is kept of a window and what is secret
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/accessibility/filter.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Filters ------------------------------- */

TEST(Filter, InteractiveRoles)
{
    EXPECT_TRUE(x::desktop::is_interactive_role("button"));
    EXPECT_TRUE(x::desktop::is_interactive_role("textbox"));
    EXPECT_FALSE(x::desktop::is_interactive_role("heading"));
    EXPECT_FALSE(x::desktop::is_interactive_role(""));
}

TEST(Filter, WordsInAnyCase)
{
    EXPECT_TRUE(x::desktop::holds_words("Save the File", "the file"));
    EXPECT_TRUE(x::desktop::holds_words("ÉCRIRE", "écrire"));
    EXPECT_TRUE(x::desktop::holds_words("anything", ""));
    EXPECT_FALSE(x::desktop::holds_words("Save", "saved"));
}

TEST(Filter, ElementOfTheOptions)
{
    x::desktop::Element heading;
    heading.role = "heading";
    heading.name = "Settings";
    heading.value = "account";
    x::desktop::ReadOptions interactive;
    interactive.interactive = true;
    x::desktop::ReadOptions account;
    account.words = "ACCOUNT";
    x::desktop::ReadOptions nothing;
    nothing.words = "nothing";

    EXPECT_TRUE(x::desktop::element_wanted(heading, {}));
    EXPECT_FALSE(x::desktop::element_wanted(heading, interactive));
    EXPECT_TRUE(x::desktop::element_wanted(heading, account));
    EXPECT_FALSE(x::desktop::element_wanted(heading, nothing));
}

TEST(Filter, SecretValueIsNeverSearched)
{
    x::desktop::Element field;
    field.role = "textbox";
    field.name = "Key";
    field.value = "hunter2";
    field.secret = true;
    x::desktop::ReadOptions options;
    options.words = "hunter";

    EXPECT_FALSE(x::desktop::element_wanted(field, options));
}

/* ------------------------------- Secrets ------------------------------- */

TEST(Filter, SecretNames)
{
    EXPECT_TRUE(x::desktop::is_secret_name("Password"));
    EXPECT_TRUE(x::desktop::is_secret_name("Mot de passe :"));
    EXPECT_TRUE(x::desktop::is_secret_name("CONTRASEÑA"));
    EXPECT_FALSE(x::desktop::is_secret_name("User name"));
    EXPECT_FALSE(x::desktop::is_secret_name(""));
}

TEST(Filter, MaskedValues)
{
    EXPECT_TRUE(x::desktop::is_masked_value("••••"));
    EXPECT_TRUE(x::desktop::is_masked_value("●●"));
    EXPECT_TRUE(x::desktop::is_masked_value("***"));
    EXPECT_FALSE(x::desktop::is_masked_value("a**"));
    EXPECT_FALSE(x::desktop::is_masked_value(""));
}
