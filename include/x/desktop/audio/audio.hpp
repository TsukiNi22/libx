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
##  @file audio.hpp

File Description:
##  Sound taken and played: PCM 16 bit, one channel
\**************************************************************/

#ifndef X_DESKTOP_AUDIO_H
    #define X_DESKTOP_AUDIO_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include <functional>       // std::function
    #include <cstdint>          // std::int16_t
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <span>             // std::span

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct AudioOptions {
    int rate = 16000; // samples per second, 16000 or 24000
};

//----------------------------------------------------------------//
/* CLASS */

// The microphone, while the object lives: pieces of 20 ms
class IAudioInput {
    public:
        // ----------- Destructor --------- //
        virtual ~IAudioInput() = default;
};

class IAudioOutput {
    public:
        // ---------- Pre-Function -------- //
        _hot virtual void play(std::span<const std::int16_t> samples) = 0; // queued
        virtual void stop(void) = 0; // what is queued is dropped

        // ----------- Destructor --------- //
        virtual ~IAudioOutput() = default;
};

// Speech found by its energy over the noise around
class VoiceDetector {
    private:
        double _noise = 0;
        int _quiet = 0;
        bool _speaking = false;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool feed(std::span<const std::int16_t> piece); // of 20 ms: someone speaks, held 500 ms after
        void reset(void);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// `piece` runs on a thread of the input. nullptr: no microphone or no sound system (error says why)
_nodiscard std::unique_ptr<x::desktop::IAudioInput> create_audio_input(const x::desktop::AudioOptions& options,
    std::function<void(std::span<const std::int16_t>)> piece, std::string& error);
_nodiscard std::unique_ptr<x::desktop::IAudioOutput> create_audio_output(const x::desktop::AudioOptions& options, std::string& error);

} // namespace end

#endif /* X_DESKTOP_AUDIO_H */
