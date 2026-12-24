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
##  @file Routine.hpp

File Description:
##  Steps kept as a text file, played again
\**************************************************************/

#ifndef X_EYES_ROUTINE_H
    #define X_EYES_ROUTINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/eyes/replay/Replay.hpp>     // x::eyes::Step
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <cstddef>                      // std::size_t
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct RunResult {
    bool done = false; // every step
    std::size_t performed = 0;
    std::string error; // why it stopped, "refused" when `allowed` said no
};

//----------------------------------------------------------------//
/* CLASS */

// Who performs the steps: a browser, a desktop
class Actor {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual bool perform(const x::eyes::Step& step) = 0;
        _nodiscard virtual std::string error(void) const = 0;

        // ----------- Destructor --------- //
        virtual ~Actor() = default;
};

// One step per line: kind, target, text, quoted when needed; '#' starts a comment
struct Routine {
    std::vector<x::eyes::Step> steps;

    _nodiscard static x::eyes::Routine parse(std::string_view text); // throws Parser, the line in the message
    _nodiscard std::string text(void) const;
    _nodiscard x::eyes::RunResult run(x::eyes::Actor& actor, const std::function<bool(const x::eyes::Step&)>& allowed) const;
};

} // namespace end

#endif /* X_EYES_ROUTINE_H */
