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
##  @file JobProbe.hpp

File Description:
##  Listener of a job in a test
\**************************************************************/

#ifndef X_TESTKIT_JOBPROBE_H
    #define X_TESTKIT_JOBPROBE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>    // _nodiscard
    #include "../app/job/Job.hpp" // x::app::Job, x::app::JobStatus
    #include <optional>           // std::optional
    #include <cstdint>            // std::uint64_t
    #include <vector>             // std::vector
    #include <mutex>              // std::mutex

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The listener of a job in a test: keeps every status, can cancel the job at a given progress
class JobProbe {
    private:
        mutable std::mutex _lock;
        std::vector<x::app::JobStatus> _seen;
        std::optional<std::uint64_t> _limit;
        x::app::Job* _job = nullptr;

        // ---------- Pre-Function -------- //
        void record_(const x::app::JobStatus& status);

    public:
        // ---------- Pre-Function -------- //
        void cancelAt(x::app::Job& job, const std::uint64_t done); // once its progress reaches `done`

        // ------------ Function ---------- //
        /* getter */
        _nodiscard x::app::JobListener listener(void); // the probe outlives the job
        _nodiscard std::vector<x::app::JobStatus> seen(void) const;
};

} // namespace end

#endif /* X_TESTKIT_JOBPROBE_H */
