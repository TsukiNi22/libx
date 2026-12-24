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
##  @file Machine.hpp

File Description:
##  State of the computer: processor, memory, disks, graphics, battery, network
\**************************************************************/

#ifndef X_APP_MACHINE_H
    #define X_APP_MACHINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint64_t
    #include <chrono>           // std::chrono::minutes
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct MemoryUse {
    std::uint64_t used = 0; // bytes
    std::uint64_t total = 0;
    std::uint64_t available = 0; // without swapping
};

struct DiskUse {
    std::filesystem::path mount; // "/", "C:\"
    std::uint64_t used = 0; // bytes
    std::uint64_t total = 0;
};

struct GpuState {
    std::string name;
    std::optional<double> load; // 0 to 1
    std::optional<std::uint64_t> used; // bytes of its memory
    std::optional<std::uint64_t> total;
    std::optional<double> temperature; // Celsius
};

struct BatteryState {
    int percent = 0;
    bool charging = false; // or full on the sector
    std::optional<std::chrono::minutes> remaining; // to empty, or to full while charging
};

struct MachineState {
    std::optional<double> cpu; // 0 to 1, since the previous read: nullopt at the first one
    x::app::MemoryUse memory;
    x::app::MemoryUse swap;
    std::vector<x::app::DiskUse> disks; // the local ones, once each
    std::vector<x::app::GpuState> gpus;
    std::optional<x::app::BatteryState> battery;
    std::optional<double> temperature; // of the processor, Celsius
    std::optional<double> pressure; // of memory, 0 to 1: time tasks waited for it (Linux), load of it (Windows)
    std::uint64_t received = 0; // bytes on every interface but loopback, since the system started
    std::uint64_t sent = 0;
};

//----------------------------------------------------------------//
/* CLASS */

class Machine {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:

        // ---------- Pre-Function -------- //
        // Cheap enough for each second; what cannot be read stays empty, never throws
        _nodiscard x::app::MachineState read(void);

        // ---------- Constructor --------- //
        // `root`: where /proc and /sys are read from (Linux, a test)
        explicit Machine(std::filesystem::path root = "/");

        // ----------- Destructor --------- //
        ~Machine();
};

} // namespace end

#endif /* X_APP_MACHINE_H */
