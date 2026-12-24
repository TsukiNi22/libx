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
##  @file Machine.cpp

File Description:
##  Unit tests of the state of the machine
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/machine/Machine.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <thread>

using namespace std::chrono_literals;

/* ------------------------------- machine ------------------------------- */

TEST(Machine, ThisOne)
{
    x::app::Machine machine;
    const x::app::MachineState first = machine.read();

    std::this_thread::sleep_for(200ms);
    const x::app::MachineState state = machine.read();

    EXPECT_FALSE(first.cpu.has_value()); // nothing before it
    EXPECT_GT(state.memory.total, 0U);
    EXPECT_LE(state.memory.used, state.memory.total);
    if (state.cpu) {
        EXPECT_GE(*state.cpu, 0.0);
        EXPECT_LE(*state.cpu, 1.0);
    }
}

#ifdef __linux__

    TEST(Machine, ReadFromFiles)
    {
        x::testkit::Sandbox sandbox;
        const std::filesystem::path root = sandbox.path("root");
        const std::function<void(const std::string&, const std::string&)> put = [&root](const std::string& name, const std::string& text) {
            x::app::write_file(root / name, text);
        };
        const std::string mount = sandbox.path().string();

        put("proc/stat", "cpu  100 0 100 700 100 0 0 0 0 0\n");
        put("proc/meminfo", "MemTotal: 1000 kB\nMemAvailable: 400 kB\nSwapTotal: 200 kB\nSwapFree: 50 kB\n");
        put("proc/mounts", "/dev/fake " + mount + " ext4 rw 0 0\n/dev/fake " + mount + " ext4 rw 0 0\n"
            "tmpfs " + mount + " tmpfs rw 0 0\n/dev/loop0 " + mount + " squashfs ro 0 0\n");
        put("proc/net/dev", "Inter-|   Receive\n face |bytes\n    lo: 9 0 0 0 0 0 0 0 9 0\n  eth0: 100 0 0 0 0 0 0 0 40 0\n");
        put("proc/pressure/memory", "some avg10=25.00 avg60=0.00 avg300=0.00 total=0\n");
        put("sys/class/hwmon/hwmon0/name", "k10temp\n");
        put("sys/class/hwmon/hwmon0/temp1_input", "45500\n");
        put("sys/class/power_supply/hid/type", "Battery\n");
        put("sys/class/power_supply/hid/scope", "Device\n");
        put("sys/class/power_supply/hid/capacity", "5\n");
        put("sys/class/power_supply/BAT0/type", "Battery\n");
        put("sys/class/power_supply/BAT0/capacity", "50\n");
        put("sys/class/power_supply/BAT0/status", "Discharging\n");
        put("sys/class/power_supply/BAT0/energy_now", "30000\n");
        put("sys/class/power_supply/BAT0/energy_full", "60000\n");
        put("sys/class/power_supply/BAT0/power_now", "10000\n");
        put("sys/class/drm/card0/device/vendor", "0x1002\n");
        put("sys/class/drm/card0/device/gpu_busy_percent", "30\n");
        put("sys/class/drm/card0/device/mem_info_vram_total", "2048\n");
        put("sys/class/drm/card0-HDMI-A-1/device/vendor", "0x1002\n");

        x::app::Machine machine(root);
        const x::app::MachineState first = machine.read();
        put("proc/stat", "cpu  200 0 200 750 150 0 0 0 0 0\n");
        const x::app::MachineState state = machine.read();

        EXPECT_FALSE(first.cpu.has_value());
        ASSERT_TRUE(state.cpu.has_value());
        EXPECT_NEAR(*state.cpu, 2.0 / 3, 0.001);
        EXPECT_EQ(state.memory.total, 1000U * 1024);
        EXPECT_EQ(state.memory.used, 600U * 1024);
        EXPECT_EQ(state.swap.used, 150U * 1024);
        ASSERT_EQ(state.disks.size(), 1U);
        EXPECT_GT(state.disks[0].total, 0U);
        EXPECT_EQ(state.received, 100U);
        EXPECT_EQ(state.sent, 40U);
        EXPECT_EQ(state.pressure, 0.25);
        EXPECT_EQ(state.temperature, 45.5);
        ASSERT_TRUE(state.battery.has_value());
        EXPECT_EQ(state.battery->percent, 50);
        EXPECT_FALSE(state.battery->charging);
        EXPECT_EQ(state.battery->remaining, std::chrono::minutes(180));
        ASSERT_EQ(state.gpus.size(), 1U);
        EXPECT_EQ(state.gpus[0].name, "AMD card0");
        EXPECT_EQ(state.gpus[0].load, 0.3);
        EXPECT_EQ(state.gpus[0].total, 2048U);
        EXPECT_FALSE(state.gpus[0].used.has_value());
    }

    TEST(Machine, NothingToRead)
    {
        x::testkit::Sandbox sandbox;
        x::app::Machine machine(sandbox.path("nothing"));
        const x::app::MachineState state = machine.read();

        EXPECT_EQ(state.memory.total, 0U);
        EXPECT_TRUE(state.disks.empty());
        EXPECT_TRUE(state.gpus.empty());
        EXPECT_FALSE(state.cpu.has_value());
        EXPECT_FALSE(state.battery.has_value());
        EXPECT_FALSE(state.temperature.has_value());
        EXPECT_FALSE(state.pressure.has_value());
    }

#endif
