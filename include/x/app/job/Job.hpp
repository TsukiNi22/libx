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
##  @file Job.hpp

File Description:
##  Long work with a progress, cancelled and resumed
\**************************************************************/

#ifndef X_APP_JOB_H
    #define X_APP_JOB_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../settings/access.hpp"   // x::app::Value
    #include <string_view>              // std::string_view
    #include <stop_token>               // std::stop_source, std::stop_token
    #include <filesystem>               // std::filesystem::path
    #include <functional>               // std::function
    #include <cstdint>                  // std::uint64_t
    #include <thread>                   // std::jthread
    #include <string>                   // std::string
    #include <mutex>                    // std::mutex

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class JobState {
    Waiting,
    Running,
    Done,
    Failed,
    Cancelled,
};

//----------------------------------------------------------------//
/* STRUCT */
struct JobStatus {
    std::string name;
    x::app::JobState state = x::app::JobState::Waiting;
    std::uint64_t done = 0;
    std::uint64_t total = 0; // 0: unknown
    std::string step; // what is being done
    std::string error; // of a Failed job
};

//----------------------------------------------------------------//
/* TYPEDEF */
class Job;
class JobControl;
using JobListener = std::function<void(const x::app::JobStatus&)>; // called from the thread of the work
using JobWork = std::function<void(x::app::JobControl&)>; // throws: the job fails

//----------------------------------------------------------------//
/* CLASS */

// What the work of a job sees of it
class JobControl {
    private:
        x::app::Job& _job;

    public:
        // ---------- Pre-Function -------- //
        void progress(const std::uint64_t done, const std::uint64_t total, std::string_view step = {});
        void save(x::app::Value checkpoint); // written at once, given back to a next run of an unfinished job
        _nodiscard std::stop_token token(void) const; // for the calls that take one
        _nodiscard bool cancelled(void) const; // true: return as soon as possible
        _nodiscard const x::app::Value& checkpoint(void) const; // null: start from the beginning

        // ---------- Constructor --------- //
        inline explicit JobControl(x::app::Job& job): _job{job} {};
};

/*
 * A long work with a progress, that can be cancelled and resumed: what it saved is kept in the checkpoint
 * file until the job is Done. A job runs once, in the calling thread (run) or in its own one (start)
*/
class Job {
    private:
        std::string _name;
        x::app::JobWork _work;
        std::filesystem::path _file; // checkpoint, empty: nothing kept
        x::app::JobListener _listener;
        x::app::Value _checkpoint;
        x::app::JobStatus _status;
        std::stop_source _stop;
        mutable std::mutex _lock; // _status
        bool _started = false;
        std::jthread _thread; // last: joined before the other members are gone

        // ---------- Pre-Function -------- //
        void claim_(void);
        void execute_(void);
        void finish_(const x::app::JobState state, const std::string& error);

        friend class x::app::JobControl;

        // ------------ Function ---------- //
        void tell_(void) const {if (this->_listener) this->_listener(this->status());}; // The listener is outside of the lock: it may cancel the job or read its status

    public:
        // ---------- Pre-Function -------- //
        void run(void); // in the calling thread
        void start(void); // in a thread of the job
        x::app::JobState wait(void); // the end of a started job

        /* getter */
        _nodiscard x::app::JobStatus status(void) const;

        // ------------ Function ---------- //
        void cancel(void) {(void)this->_stop.request_stop();}; // asks the work to stop, from any thread

        // ---------- Constructor --------- //
        Job(std::string name, x::app::JobWork work, std::filesystem::path checkpoint = {}, x::app::JobListener listener = {});
        Job(const x::app::Job&) = delete;
        x::app::Job& operator=(const x::app::Job&) = delete;

        // ----------- Destructor --------- //
        ~Job(); // cancels and waits
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* report */
_nodiscard std::string_view job_state_name(const x::app::JobState state);
_nodiscard std::string job_text(const x::app::JobStatus& status); // one line: "name: state 42% step"
_nodiscard x::app::Value job_json(const x::app::JobStatus& status);

//----------------------------------------------------------------//
/* FUNCTION */
inline std::stop_token x::app::JobControl::token(void) const           {return this->_job._stop.get_token();};
inline bool x::app::JobControl::cancelled(void) const                  {return this->_job._stop.stop_requested();};
inline const x::app::Value& x::app::JobControl::checkpoint(void) const {return this->_job._checkpoint;};

} // namespace end

#endif /* X_APP_JOB_H */
