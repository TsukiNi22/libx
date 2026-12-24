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
##  @file machine.cpp

File Description:
##  State of the machine on Linux, read from /proc and /sys
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/machine.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <sstream>
#include <array>
#include <set>

static constexpr std::uint64_t KIBIBYTE = 1024;

//----------------------------------------------------------------//
/* FUNCTION */

// The first line, "" when unreadable
static std::string first_line(const std::filesystem::path& file)
{
    std::ifstream stream(file);
    std::string line;

    (void)std::getline(stream, line);
    return line;
}

static std::optional<std::uint64_t> number(const std::filesystem::path& file)
{
    const std::string text = first_line(file);
    std::uint64_t value = 0;

    if (std::from_chars(text.data(), text.data() + text.size(), value).ec != std::errc()) return std::nullopt;
    return value;
}

// Sorted: the same order at each read
static std::vector<std::filesystem::path> entries(const std::filesystem::path& folder)
{
    std::vector<std::filesystem::path> found;
    std::error_code error;

    for (std::filesystem::directory_iterator entry(folder, error), end; !error && entry != end; entry.increment(error))
        found.push_back(entry->path());
    std::ranges::sort(found);
    return found;
}

static void read_ticks(const std::filesystem::path& root, x::app::platform::CpuTicks& ticks)
{
    std::istringstream line(first_line(root / "proc/stat"));
    std::array<std::uint64_t, 8> values = {}; // user nice system idle iowait irq softirq steal (guests are in user)
    std::string name;

    line >> name;
    for (std::uint64_t& value: values)
        line >> value;
    for (const std::uint64_t value: values)
        ticks.total += value;
    ticks.busy = ticks.total - values[3] - values[4];
}

static void read_memory(const std::filesystem::path& root, x::app::MachineState& state)
{
    std::ifstream stream(root / "proc/meminfo");
    std::uint64_t swapFree = 0;

    for (std::string line; std::getline(stream, line);) {
        std::istringstream words(line);
        std::string name;
        std::uint64_t value = 0;
        words >> name >> value;
        value *= KIBIBYTE;
        if (name == "MemTotal:") state.memory.total = value;
        else if (name == "MemAvailable:") state.memory.available = value;
        else if (name == "SwapTotal:") state.swap.total = value;
        else if (name == "SwapFree:") swapFree = value;
    }
    state.memory.used = state.memory.total - std::min(state.memory.available, state.memory.total);
    state.swap.available = swapFree;
    state.swap.used = state.swap.total - std::min(swapFree, state.swap.total);
}

// Spaces and others are written as "\040" in the mounts
static std::string unescaped(const std::string& text)
{
    std::string result;

    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned code = 0;
        if (text[i] == '\\' && i + 3 < text.size() && std::from_chars(text.data() + i + 1, text.data() + i + 4, code, 8).ptr == text.data() + i + 4) {
            result += static_cast<char>(code);
            i += 3;
        } else {
            result += text[i];
        }
    }
    return result;
}

static void read_disks(const std::filesystem::path& root, std::vector<x::app::DiskUse>& disks)
{
    std::ifstream stream(root / "proc/mounts");
    std::set<std::string> devices; // once each: subvolumes and binds show the same one

    for (std::string line; std::getline(stream, line);) {
        std::istringstream words(line);
        std::string device;
        std::string mount;
        std::string type;
        words >> device >> mount >> type;
        // Images of packages and discs are always full
        if ((!device.starts_with("/dev/") && type != "zfs") || type == "squashfs" || type == "iso9660" || type == "erofs") continue;
        if (devices.contains(device)) continue;

        std::error_code error;
        const std::filesystem::path path = unescaped(mount);
        const std::filesystem::space_info space = std::filesystem::space(path, error);
        if (error || space.capacity == 0 || space.capacity == static_cast<std::uintmax_t>(-1)) continue;
        devices.insert(device);
        disks.push_back({.mount = path, .used = space.capacity - std::min(space.free, space.capacity), .total = space.capacity});
    }
}

static std::optional<double> degrees(const std::filesystem::path& file) // of a value in thousandths
{
    const std::optional<std::uint64_t> value = number(file);

    return value ? std::optional(static_cast<double>(*value) / 1000) : std::nullopt;
}

static std::optional<double> processor_heat(const std::filesystem::path& root)
{
    static constexpr std::array<std::string_view, 4> sensors = {"coretemp", "k10temp", "zenpower", "cpu_thermal"};

    for (const std::filesystem::path& sensor: entries(root / "sys/class/hwmon"))
        if (std::ranges::find(sensors, first_line(sensor / "name")) != sensors.end()) return degrees(sensor / "temp1_input");
    for (const std::filesystem::path& zone: entries(root / "sys/class/thermal"))
        if (first_line(zone / "type") == "x86_pkg_temp") return degrees(zone / "temp");
    return std::nullopt;
}

// "some avg10=1.23 ...": the share of the last seconds some task waited for memory
static std::optional<double> memory_pressure(const std::filesystem::path& root)
{
    const std::string line = first_line(root / "proc/pressure/memory");
    const std::size_t found = line.find("avg10=");
    double percent = 0;

    if (found == std::string::npos || std::from_chars(line.data() + found + 6, line.data() + line.size(), percent).ec != std::errc())
        return std::nullopt;
    return percent / 100;
}

// "  eth0: <received> and seven counts, <sent> ..."
static void read_network(const std::filesystem::path& root, x::app::MachineState& state)
{
    std::ifstream stream(root / "proc/net/dev");

    for (std::string line; std::getline(stream, line);) {
        const std::size_t colon = line.find(':');
        if (colon == std::string::npos) continue; // the titles
        std::string name = line.substr(0, colon);
        name.erase(0, name.find_first_not_of(' '));
        if (name == "lo") continue;

        std::istringstream words(line.substr(colon + 1));
        std::array<std::uint64_t, 9> values = {};
        for (std::uint64_t& value: values)
            words >> value;
        state.received += values[0];
        state.sent += values[8];
    }
}

// Energy (or charge) left over what flows: nullopt when nothing flows
static std::optional<std::chrono::minutes> time_left(const std::filesystem::path& supply, const bool charging)
{
    for (const auto &[unit, flow]: {std::pair{"energy", "power_now"}, std::pair{"charge", "current_now"}}) {
        const std::optional<std::uint64_t> now = number(supply / (std::string(unit) + "_now"));
        const std::optional<std::uint64_t> full = number(supply / (std::string(unit) + "_full"));
        const std::optional<std::uint64_t> rate = number(supply / flow);
        if (!now || !full || !rate || *rate == 0) continue;

        const std::uint64_t left = charging ? *full - std::min(*now, *full) : *now;
        return std::chrono::minutes(left * 60 / *rate);
    }
    return std::nullopt;
}

static std::optional<x::app::BatteryState> read_battery(const std::filesystem::path& root)
{
    for (const std::filesystem::path& supply: entries(root / "sys/class/power_supply")) {
        const std::optional<std::uint64_t> percent = number(supply / "capacity");
        // Scope "Device": the battery of a mouse or a headset
        if (first_line(supply / "type") != "Battery" || first_line(supply / "scope") == "Device" || !percent) continue;

        const std::string status = first_line(supply / "status");
        x::app::BatteryState battery;
        battery.percent = static_cast<int>(std::min<std::uint64_t>(*percent, 100));
        battery.charging = status == "Charging" || status == "Full" || status == "Not charging";
        if (status == "Charging" || status == "Discharging") battery.remaining = time_left(supply, battery.charging);
        return battery;
    }
    return std::nullopt;
}

// AMD cards tell their load in sysfs, NVIDIA ones are asked to their tool
static void read_cards(const std::filesystem::path& root, std::vector<x::app::GpuState>& cards)
{
    for (const std::filesystem::path& card: entries(root / "sys/class/drm")) {
        const std::string name = card.filename().string();
        const std::filesystem::path device = card / "device";
        // "card0", not its outputs ("card0-HDMI-A-1")
        if (!name.starts_with("card") || name.find('-') != std::string::npos || first_line(device / "vendor") != "0x1002") continue;

        x::app::GpuState state;
        state.name = first_line(device / "product_name");
        if (state.name.empty()) state.name = "AMD " + name;
        if (const std::optional<std::uint64_t> load = number(device / "gpu_busy_percent")) state.load = static_cast<double>(*load) / 100;
        state.used = number(device / "mem_info_vram_used");
        state.total = number(device / "mem_info_vram_total");
        for (const std::filesystem::path& sensor: entries(device / "hwmon"))
            if (!state.temperature) state.temperature = degrees(sensor / "temp1_input");
        cards.push_back(std::move(state));
    }
}

bool x::app::platform::read_machine(const std::filesystem::path& root, x::app::MachineState& state, x::app::platform::CpuTicks& ticks)
{
    std::error_code error;

    read_ticks(root, ticks);
    read_memory(root, state);
    read_disks(root, state.disks);
    read_network(root, state);
    read_cards(root, state.gpus);
    state.battery = read_battery(root);
    state.temperature = processor_heat(root);
    state.pressure = memory_pressure(root);
    // The tool tells of this machine, not of another root
    return root == "/" && std::filesystem::exists(root / "proc/driver/nvidia", error);
}
