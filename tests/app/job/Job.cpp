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
##  @file Job.cpp

File Description:
##  Unit tests of Job
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/JobProbe.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/app/job/Job.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

// Counts to ten, saving where it is: what a resumed job starts from
static void count(x::app::JobControl& control)
{
    int i = control.checkpoint().is_number() ? control.checkpoint().get<int>() : 0;

    while (i < 10 && !control.cancelled()) {
        ++i;
        control.save(i);
        control.progress(static_cast<std::uint64_t>(i), 10, "counting");
    }
}

TEST(Job, DoneRemovesTheCheckpoint)
{
    x::testkit::Sandbox sandbox;
    x::testkit::JobProbe probe;
    x::app::Job job("count", count, sandbox.path("count.json"), probe.listener());

    job.run();
    EXPECT_EQ(job.status().state, x::app::JobState::Done);
    EXPECT_EQ(job.status().done, 10U);
    EXPECT_EQ(probe.seen().front().state, x::app::JobState::Running);
    EXPECT_EQ(probe.seen().size(), 12U);
    EXPECT_FALSE(std::filesystem::exists(sandbox.path("count.json")));
}

TEST(Job, CancelledIsResumed)
{
    x::testkit::Sandbox sandbox;
    x::testkit::JobProbe probe;
    x::app::Job first("count", count, sandbox.path("count.json"), probe.listener());

    probe.cancelAt(first, 4);
    first.start();
    EXPECT_EQ(first.wait(), x::app::JobState::Cancelled);
    EXPECT_EQ(x::app::read_file(sandbox.path("count.json")), "4");

    x::testkit::JobProbe again;
    x::app::Job second("count", count, sandbox.path("count.json"), again.listener());
    second.run();
    EXPECT_EQ(second.status().state, x::app::JobState::Done);
    EXPECT_EQ(again.seen()[1].done, 5U);
}

TEST(Job, CancelledBeforeItsStart)
{
    bool ran = false;
    x::app::Job job("never", [&ran](x::app::JobControl&) {ran = true;});

    job.cancel();
    job.run();
    EXPECT_EQ(job.status().state, x::app::JobState::Cancelled);
    EXPECT_FALSE(ran);
}

TEST(Job, Failures)
{
    x::app::Job job("broken", [](x::app::JobControl&) {throw std::runtime_error("no disk");}); // xstyle: ignore LU-EXCEPTION - test: a foreign exception on purpose

    job.run();
    EXPECT_EQ(job.status().state, x::app::JobState::Failed);
    EXPECT_EQ(x::app::job_text(job.status()), "broken: failed (no disk)");
    EXPECT_EQ(x::app::job_json(job.status())["state"], "failed");
    EXPECT_THROW(job.run(), utils::exception::ErrorException);
    EXPECT_THROW(x::app::Job("empty", {}), utils::exception::ErrorException);
}

TEST(Job, BrokenCheckpointStartsOver)
{
    x::testkit::Sandbox sandbox;
    x::app::write_file(sandbox.path("count.json"), "{ not json");
    x::app::Job job("count", count, sandbox.path("count.json"));

    job.run();
    EXPECT_EQ(job.status().state, x::app::JobState::Done);
}
