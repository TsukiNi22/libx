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
##  State of the machine: processor, memory, disks, cards, battery, network
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/machine.hpp"
#include "x/app/machine/Machine.hpp"
#include "x/app/process/Command.hpp"
#include <string_view>
#include <algorithm>
#include <charconv>
#include <utility>

static constexpr std::uint64_t MEBIBYTE = 1024 * 1024;

struct x::app::Machine::Impl {
    std::filesystem::path root;
    x::app::platform::CpuTicks previous;
};

//----------------------------------------------------------------//
/* FUNCTION */

// nullopt: not a number ("[N/A]")
static std::optional<std::uint64_t> number(const std::string_view text)
{
    std::uint64_t value = 0;
    const std::from_chars_result result = std::from_chars(text.data(), text.data() + text.size(), value);

    return result.ec == std::errc() ? std::optional(value) : std::nullopt;
}

// One card of "name, load, used, total, temperature"
static void add_card(std::vector<x::app::GpuState>& cards, std::string_view line)
{
    std::vector<std::string_view> fields;

    for (std::size_t end = line.find(", "); end != std::string_view::npos; end = line.find(", ")) {
        fields.push_back(line.substr(0, end));
        line.remove_prefix(end + 2);
    }
    fields.push_back(line);
    if (fields.size() != 5) return;

    x::app::GpuState card;
    card.name = fields[0];
    if (const std::optional<std::uint64_t> load = number(fields[1])) card.load = static_cast<double>(*load) / 100;
    if (const std::optional<std::uint64_t> used = number(fields[2])) card.used = *used * MEBIBYTE;
    if (const std::optional<std::uint64_t> total = number(fields[3])) card.total = *total * MEBIBYTE;
    if (const std::optional<std::uint64_t> heat = number(fields[4])) card.temperature = static_cast<double>(*heat);
    cards.push_back(std::move(card));
}

static void nvidia_cards(std::vector<x::app::GpuState>& cards)
{
    x::app::CommandOptions options;

    options.timeout = std::chrono::seconds(1);
    options.errors = x::app::ErrorOutput::Dropped;

    const x::app::CommandResult result = x::app::run_command("nvidia-smi",
        {"--query-gpu=name,utilization.gpu,memory.used,memory.total,temperature.gpu", "--format=csv,noheader,nounits"}, options);
    std::string_view rest = result.output;

    if (result.code != 0) return;
    while (!rest.empty()) {
        const std::size_t end = rest.find('\n');
        std::string_view line = rest.substr(0, end);
        rest.remove_prefix(end == std::string_view::npos ? rest.size() : end + 1);
        if (line.ends_with('\r')) line.remove_suffix(1);
        add_card(cards, line);
    }
}

x::app::MachineState x::app::Machine::read(void)
{
    x::app::MachineState state;
    x::app::platform::CpuTicks ticks;

    try {
        if (x::app::platform::read_machine(this->_impl->root, state, ticks)) nvidia_cards(state.gpus);
    } catch (...) {} // what was read is kept

    const x::app::platform::CpuTicks previous = std::exchange(this->_impl->previous, ticks);
    if (previous.total > 0 && ticks.total > previous.total) {
        const double busy = static_cast<double>(ticks.busy) - static_cast<double>(previous.busy);
        state.cpu = std::clamp(busy / static_cast<double>(ticks.total - previous.total), 0.0, 1.0);
    }
    return state;
}

x::app::Machine::Machine(std::filesystem::path root)
: _impl{std::make_unique<Impl>(std::move(root), x::app::platform::CpuTicks{})}
{}

x::app::Machine::~Machine() = default;
