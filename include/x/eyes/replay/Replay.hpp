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
##  @file Replay.hpp

File Description:
##  What was done, step by step, with pictures for some days
\**************************************************************/

#ifndef X_EYES_REPLAY_H
    #define X_EYES_REPLAY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/desktop/screen/Image.hpp>   // x::desktop::Image
    #include <filesystem>                   // std::filesystem::path
    #include <cstdint>                      // std::int64_t, std::uint64_t
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Step {
    std::int64_t at = 0; // milliseconds since the epoch, 0: now
    std::string kind; // "open", "click", "type", "key", "scroll", "wait"...
    std::string target; // url, ref or name of the control
    std::string text; // never a secret
    std::string image; // file of the replay, "" = none
};

//----------------------------------------------------------------//
/* CLASS */

// <folder>/steps.jsonl and its pictures, private
class Replay {
    private:
        std::filesystem::path _folder;

    public:
        // ---------- Pre-Function -------- //
        void add(x::eyes::Step step, const x::desktop::Image* image = nullptr); // throws Write
        _nodiscard std::vector<x::eyes::Step> steps(void) const;
        // Over `days` or `bytes`: the oldest pictures first, the steps are kept
        static void trim(const std::filesystem::path& folder, const int days, const std::uint64_t bytes);

        // ---------- Constructor --------- //
        explicit Replay(std::filesystem::path folder);
};

} // namespace end

#endif /* X_EYES_REPLAY_H */
