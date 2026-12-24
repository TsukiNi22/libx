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
##  @file machine.hpp

File Description:
##  What the system tells of the machine, one version per platform
\**************************************************************/

#ifndef X_APP_PLATFORM_MACHINE_H
    #define X_APP_PLATFORM_MACHINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/machine/Machine.hpp" // x::app::MachineState
    #include <filesystem>                // std::filesystem::path
    #include <cstdint>                   // std::uint64_t

// Internal: the readings of each system (platform/linux, platform/macos, platform/windows)
namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Processor time since the system started, total 0: not told
struct CpuTicks {
    std::uint64_t busy = 0;
    std::uint64_t total = 0;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Everything but the load of the processor, given as ticks. true: nvidia-smi is worth asking for its cards
_nodiscard bool read_machine(const std::filesystem::path& root, x::app::MachineState& state, x::app::platform::CpuTicks& ticks);

} // namespace end

#endif /* X_APP_PLATFORM_MACHINE_H */
