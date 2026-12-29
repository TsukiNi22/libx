/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file suggest.cpp

File Description:
##  Unit tests of the suggestions of a command line
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/Sandbox.hpp"
#include <x/term/complete/suggest.hpp>
#include <gtest/gtest.h>
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

/* ------------------------------- helpers ------------------------------- */

// One fixed value per kind, so that a test tells which kind was asked
static std::vector<std::string> fake_values(const x::term::ArgKind kind, std::string_view, const std::filesystem::path&)
{
    return {"kind" + std::to_string(static_cast<int>(kind))};
}

static std::string value_of(const x::term::ArgKind kind)
{
    return "kind" + std::to_string(static_cast<int>(kind));
}

static std::vector<x::term::Suggestion> ask(const std::string& text)
{
    static const x::term::CommandTable table = [](void) {
        x::term::CommandTable made;

        made.parse("[tool] does things\n-a --all | every one\n!-f --force | no question\n-u=user | as\n"
            "-m --message=text | why\n> add file... | stage\n> move branch host | move\n!> wipe | remove all\n"
            "[tool add]\n-n --dry-run | change nothing\n[sudo] as another\n-u --user=user | this user\n"
            "[timeout] stop late\n-s=signal | signal\n[files] read them\n-v | say more\n");
        return made;
    }();

    return x::term::suggest(table, x::term::split_line(text, {}), fake_values);
}

static std::vector<std::string> texts(const std::string& text)
{
    std::vector<std::string> found;

    for (const x::term::Suggestion& suggestion: ask(text))
        found.push_back(suggestion.value);
    return found;
}

static bool has(const std::string& text, const std::string& value)
{
    const std::vector<std::string> found = texts(text);

    return std::ranges::find(found, value) != found.end();
}

/* ------------------------------- split_line ------------------------------- */

TEST(complete_split, QuotesEscapesAndOperators)
{
    const x::term::CommandLine line = x::term::split_line("a 'b c' \"d\\\"e\" f\\ g|h 2>out && i ty", {});

    EXPECT_EQ(line.words, (std::vector<std::string>{"a", "b c", "d\"e", "f g", "|", "h", "2>", "out", "&&", "i"}));
    EXPECT_EQ(line.typed, "ty");
    EXPECT_EQ(x::term::split_line("ls ", {}).typed, "");
    EXPECT_EQ(x::term::split_line("cat 'an open", {}).typed, "an open");
    EXPECT_EQ(x::term::split_line("é€ 😀", {}).typed, "😀");
}

/* ------------------------------- suggest ------------------------------- */

TEST(complete_suggest, CommandNames)
{
    EXPECT_TRUE(has("too", "tool"));
    EXPECT_TRUE(has("ls | too", "tool"));
    EXPECT_TRUE(has("x && sudo too", "tool"));
    EXPECT_TRUE(has("VAR=1 nohup too", "tool"));
    EXPECT_TRUE(has("too", value_of(x::term::ArgKind::Command)));
}

TEST(complete_suggest, SubcommandsDestructiveLast)
{
    const std::vector<x::term::Suggestion> found = ask("tool ");

    ASSERT_EQ(found.size(), 3u);
    EXPECT_EQ(found[0].value, "add");
    EXPECT_EQ(found[2].value, "wipe");
    EXPECT_TRUE(found[2].destructive);
}

TEST(complete_suggest, Flags)
{
    EXPECT_TRUE(has("tool -", "--all"));
    EXPECT_FALSE(has("tool -a -", "--all")); // already given, under its other name too
    EXPECT_TRUE(ask("tool -").back().destructive);
    EXPECT_TRUE(has("tool add -", "--dry-run"));
    EXPECT_FALSE(has("tool add -", "--all"));
}

TEST(complete_suggest, ValuesOfFlagsAndArguments)
{
    EXPECT_EQ(texts("tool -u "), (std::vector<std::string>{value_of(x::term::ArgKind::User)}));
    EXPECT_EQ(texts("tool -am "), (std::vector<std::string>{value_of(x::term::ArgKind::Text)}));
    EXPECT_EQ(texts("tool -u=k"), (std::vector<std::string>{"-u=" + value_of(x::term::ArgKind::User)}));
    EXPECT_EQ(texts("tool add one "), (std::vector<std::string>{value_of(x::term::ArgKind::File)}));
    EXPECT_EQ(texts("tool move "), (std::vector<std::string>{value_of(x::term::ArgKind::Branch)}));
    EXPECT_EQ(texts("tool move main "), (std::vector<std::string>{value_of(x::term::ArgKind::Host)}));
    EXPECT_TRUE(texts("tool move main there ").empty());
    EXPECT_EQ(texts("unknown "), (std::vector<std::string>{value_of(x::term::ArgKind::File)}));
    EXPECT_EQ(texts("tool add > "), (std::vector<std::string>{value_of(x::term::ArgKind::File)}));
    EXPECT_EQ(texts("echo $HO"), (std::vector<std::string>{"$" + value_of(x::term::ArgKind::Variable)}));
}

TEST(complete_suggest, Wrappers)
{
    EXPECT_TRUE(has("sudo -", "--user"));
    EXPECT_EQ(texts("sudo -u "), (std::vector<std::string>{value_of(x::term::ArgKind::User)}));
    EXPECT_TRUE(has("sudo -u root tool ", "add"));
    EXPECT_TRUE(has("timeout -s TERM 5 tool ", "add"));
    EXPECT_EQ(texts("timeout "), (std::vector<std::string>{value_of(x::term::ArgKind::Number)}));
}

/* ------------------------------- fill ------------------------------- */

TEST(complete_fill, OneCommonPartOrNothing)
{
    EXPECT_EQ(x::term::fill({}, "ab"), "ab");
    EXPECT_EQ(x::term::fill({{.value = "abcd"}}, "a"), "abcd");
    EXPECT_EQ(x::term::fill({{.value = "abcd"}, {.value = "abce"}}, "a"), "abc");
    EXPECT_EQ(x::term::fill({{.value = "xy"}, {.value = "zt"}}, ""), "");
}

TEST(complete_fill, NeverADestructiveFlagAloneNorHalfACharacter)
{
    EXPECT_EQ(x::term::fill({{.value = "--force-all"}, {.value = "--force", .destructive = true}}, "--f"), "--f");
    EXPECT_EQ(x::term::fill({{.value = "é"}, {.value = "è"}}, ""), ""); // the two begin with the same byte
}

/* ------------------------------- live_values ------------------------------- */

TEST(complete_values, FilesAndBranchesOfAFolder)
{
    const x::testkit::Sandbox sandbox;

    std::filesystem::create_directories(sandbox.path("home/work/sub"));
    std::filesystem::create_directories(sandbox.path("home/work/.git/refs/heads/feat"));
    std::ofstream(sandbox.path("home/work/file.txt")) << "x";
    std::ofstream(sandbox.path("home/work/.hidden")) << "x";
    std::ofstream(sandbox.path("home/work/.git/refs/heads/feat/one")) << "x";
    std::ofstream(sandbox.path("home/work/.git/packed-refs")) << "0123 refs/heads/old\n";

    const std::filesystem::path work = sandbox.path("home/work");

    EXPECT_EQ(x::term::live_values(x::term::ArgKind::File, "", work), (std::vector<std::string>{"file.txt", "sub/"}));
    EXPECT_EQ(x::term::live_values(x::term::ArgKind::File, ".h", work), (std::vector<std::string>{".hidden"}));
    EXPECT_EQ(x::term::live_values(x::term::ArgKind::Folder, "", work), (std::vector<std::string>{"sub/"}));
    EXPECT_EQ(x::term::live_values(x::term::ArgKind::File, "~/work/f", {}), (std::vector<std::string>{"~/work/file.txt"}));
    EXPECT_EQ(x::term::live_values(x::term::ArgKind::Branch, "", sandbox.path("home/work/sub")),
        (std::vector<std::string>{"feat/one", "old"}));
    EXPECT_TRUE(x::term::live_values(x::term::ArgKind::Text, "", work).empty());
}

TEST(complete_values, HostsOfSsh)
{
    const x::testkit::Sandbox sandbox;

    std::filesystem::create_directories(sandbox.path("home/.ssh"));
    std::ofstream(sandbox.path("home/.ssh/config")) << "Host zz-one zz-two *.zz\n    User zz-user\n";
    std::ofstream(sandbox.path("home/.ssh/known_hosts")) << "zz-known,10.0.0.1 ssh-ed25519 AAAA\n|1|zz-hashed|x ssh-rsa AAAA\n";

    EXPECT_EQ(x::term::live_values(x::term::ArgKind::Host, "zz-", {}), (std::vector<std::string>{"zz-known", "zz-one", "zz-two"}));
}
