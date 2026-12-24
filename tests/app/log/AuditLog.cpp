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
##  @file AuditLog.cpp

File Description:
##  Unit tests of AuditLog
\**************************************************************/

#include "x/app/log/AuditLog.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <thread>

/* ------------------------------- AuditLog ------------------------------- */

TEST(AuditLog, EntriesAsLines)
{
    x::testkit::Sandbox sandbox;
    x::app::AuditLog log(sandbox.path("logs"));
    std::vector<x::app::Value> seen;

    log.setListener([&seen](const x::app::Value& entry) {seen.push_back(entry);});
    log.write(x::app::Level::Info, "session", "s1", "opened", {{"peer", "a"}});
    log.write(x::app::Level::Alert, "auth", "", "refused \xff"); // invalid UTF-8 from the network

    ASSERT_EQ(seen.size(), 2u);
    EXPECT_TRUE(log.file().filename().string().starts_with("audit-"));
    EXPECT_EQ(log.file().extension(), ".jsonl");

    const std::string text = *x::app::read_file(log.file());
    const x::app::Value first = x::app::Value::parse(text.substr(0, text.find('\n')));
    EXPECT_EQ(first["level"], "info");
    EXPECT_EQ(first["cat"], "session");
    EXPECT_EQ(first["session"], "s1");
    EXPECT_EQ(first["msg"], "opened");
    EXPECT_EQ(first["peer"], "a");
    EXPECT_GT(first["ts"].get<long long>(), 1700000000000LL);
    EXPECT_NE(text.find("\"level\":\"alert\""), std::string::npos);
}

TEST(AuditLog, AppendsAndCapsMemory)
{
    x::testkit::Sandbox sandbox;

    x::app::AuditLog(sandbox.path("logs")).write(x::app::Level::Warn, "c", "", "before");

    x::app::AuditLog log(sandbox.path("logs"), "audit", 3);
    for (int i = 0; i < 5; ++i)
        log.write(x::app::Level::Info, "c", "", std::to_string(i));
    ASSERT_EQ(log.recent().size(), 3u);
    EXPECT_EQ(log.recent().front()["msg"], "2");
    ASSERT_EQ(log.recent(1).size(), 1u);
    EXPECT_EQ(log.recent(1).front()["msg"], "4");
    EXPECT_NE(x::app::read_file(log.file())->find("before"), std::string::npos);
}

TEST(AuditLog, Threads)
{
    x::testkit::Sandbox sandbox;
    x::app::AuditLog log(sandbox.path("logs"));
    std::vector<std::jthread> threads; // xstyle: ignore LU-THREADS - test: threads of the test itself

    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&log]() {
            for (int i = 0; i < 50; ++i) log.write(x::app::Level::Info, "c", "", "m");
        });
    threads.clear();
    EXPECT_EQ(log.recent(1000).size(), 200u);

    const std::string text = *x::app::read_file(log.file());
    EXPECT_EQ(std::count(text.begin(), text.end(), '\n'), 200);
}
