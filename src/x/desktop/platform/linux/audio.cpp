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
##  @file audio.cpp

File Description:
##  Sound through the simple API of PulseAudio (or PipeWire), loaded at the first use
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/audio/audio.hpp"
#include <condition_variable>
#include <algorithm>
#include <utility>                // std::exchange
#include <thread>
#include <vector>
#include <mutex>
#include <deque>

//----------------------------------------------------------------//
/* DEFINE */

/* values of pulse/sample.h and pulse/def.h, part of its stable ABI */
#define PULSE_PLAYBACK 1
#define PULSE_RECORD 2
#define PULSE_S16LE 3
#define PULSE_DEFAULT static_cast<std::uint32_t>(-1)

#define PIECES_PER_SECOND 50 // 20 ms each
#define QUEUED_PIECES 5 // of the server when playing: what stop() cannot drop
#define LOWEST_RATE 8000
#define HIGHEST_RATE 48000

//----------------------------------------------------------------//
/* STRUCT */

// The ABI of libpulse-simple used here, declared to build without its headers
struct PulseSpec {
    int format;
    std::uint32_t rate;
    std::uint8_t channels;
};

struct PulseBuffer {
    std::uint32_t maxlength;
    std::uint32_t tlength;
    std::uint32_t prebuf;
    std::uint32_t minreq;
    std::uint32_t fragsize;
};

struct PulseLibrary {
    utils::encapsulation::SharedObject object{"libpulse-simple.so.0"};
    void* (*open)(const char*, const char*, int, const char*, const char*, const PulseSpec*, const void*, const PulseBuffer*, int*)
        = load<void* (*)(const char*, const char*, int, const char*, const char*, const PulseSpec*, const void*, const PulseBuffer*, int*)>("pa_simple_new");
    int (*read)(void*, void*, std::size_t, int*) = load<int (*)(void*, void*, std::size_t, int*)>("pa_simple_read");
    int (*write)(void*, const void*, std::size_t, int*) = load<int (*)(void*, const void*, std::size_t, int*)>("pa_simple_write");
    int (*flush)(void*, int*) = load<int (*)(void*, int*)>("pa_simple_flush");
    void (*free)(void*) = load<void (*)(void*)>("pa_simple_free");
    // of libpulse, which the other one needs
    const char* (*message)(int) = load<const char* (*)(int)>("pa_strerror");

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};
};

//----------------------------------------------------------------//
/* TOOLS */

// Loaded once, nullptr when the library is not installed
_cold static PulseLibrary* library(void)
{
    static const std::unique_ptr<PulseLibrary> loaded = [](void) -> std::unique_ptr<PulseLibrary> {
        try {
            return std::make_unique<PulseLibrary>();
        } catch (const utils::exception::IException& e) {
            return nullptr;
        }
    }();

    return loaded.get();
}

// A stream of the sound server, nullptr: none (error says why)
_cold static std::shared_ptr<void> open_stream(const x::desktop::AudioOptions& options, const int direction, std::string& error)
{
    PulseLibrary* pulse = library();

    error.clear();
    if (options.rate < LOWEST_RATE || options.rate > HIGHEST_RATE) {
        error = "the rate of a sound is between 8000 and 48000";
        return nullptr;
    }
    if (pulse == nullptr) {
        error = "libpulse-simple is not installed";
        return nullptr;
    }

    const PulseSpec spec = {PULSE_S16LE, static_cast<std::uint32_t>(options.rate), 1};
    const std::uint32_t piece = static_cast<std::uint32_t>(options.rate / PIECES_PER_SECOND * sizeof(std::int16_t));
    const PulseBuffer buffer = {PULSE_DEFAULT, piece * QUEUED_PIECES, PULSE_DEFAULT, PULSE_DEFAULT, piece};
    int failure = 0;
    void* stream = pulse->open(nullptr, "libx", direction, nullptr, direction == PULSE_RECORD ? "microphone" : "sound",
        &spec, nullptr, &buffer, &failure);

    if (stream == nullptr) {
        error = std::string(direction == PULSE_RECORD ? "no microphone: " : "no sound output: ") + pulse->message(failure);
        return nullptr;
    }
    return std::shared_ptr<void>(stream, [pulse](void* open) {pulse->free(open);});
}

//----------------------------------------------------------------//
/* CLASS */

class PulseInput final: public x::desktop::IAudioInput {
    private:
        std::jthread _thread;

    public:
        // ---------- Constructor --------- //
        explicit PulseInput(const std::shared_ptr<void>& stream, const std::size_t samples,
            std::function<void(std::span<const std::int16_t>)> piece);
};

class PulseOutput final: public x::desktop::IAudioOutput {
    private:
        std::shared_ptr<void> _stream; // of the thread only
        const std::size_t _samples; // of a piece
        std::deque<std::int16_t> _queued;
        bool _dropped = false;
        std::mutex _lock;
        std::condition_variable_any _wake;
        std::jthread _thread; // last: stopped before the rest goes

        // ---------- Pre-Function -------- //
        void write_(const std::stop_token& stop);

    public:
        // ---------- Pre-Function -------- //
        void play(std::span<const std::int16_t> samples) override;
        void stop(void) override;

        // ---------- Constructor --------- //
        explicit PulseOutput(std::shared_ptr<void> stream, const std::size_t samples);
};

//----------------------------------------------------------------//
/* FUNCTION */

/* input */
PulseInput::PulseInput(const std::shared_ptr<void>& stream, const std::size_t samples,
    std::function<void(std::span<const std::int16_t>)> piece)
{
    this->_thread = std::jthread([stream, samples, piece = std::move(piece)](const std::stop_token stop) {
        std::vector<std::int16_t> buffer(samples);
        int failure = 0;

        while (!stop.stop_requested()) {
            if (library()->read(stream.get(), buffer.data(), buffer.size() * sizeof(std::int16_t), &failure) < 0) return;
            if (!stop.stop_requested() && piece) piece(buffer);
        }
    });
}

/* output */
PulseOutput::PulseOutput(std::shared_ptr<void> stream, const std::size_t samples): _stream{std::move(stream)}, _samples{samples}
{
    this->_thread = std::jthread([this](const std::stop_token stop) {this->write_(stop);});
}

void PulseOutput::write_(const std::stop_token& stop)
{
    std::vector<std::int16_t> piece;
    int failure = 0;

    while (true) {
        bool dropped = false;
        {
            std::unique_lock guard(this->_lock);
            if (!this->_wake.wait(guard, stop, [this](void) {return this->_dropped || !this->_queued.empty();})) return;
            dropped = std::exchange(this->_dropped, false);
            const std::size_t count = std::min(this->_queued.size(), this->_samples);
            piece.assign(this->_queued.begin(), this->_queued.begin() + static_cast<std::ptrdiff_t>(count));
            this->_queued.erase(this->_queued.begin(), this->_queued.begin() + static_cast<std::ptrdiff_t>(count));
        }
        if (dropped) (void)library()->flush(this->_stream.get(), &failure);
        if (!piece.empty()) (void)library()->write(this->_stream.get(), piece.data(), piece.size() * sizeof(std::int16_t), &failure);
    }
}

void PulseOutput::play(std::span<const std::int16_t> samples)
{
    {
        const std::scoped_lock guard(this->_lock);
        this->_queued.insert(this->_queued.end(), samples.begin(), samples.end());
    }
    this->_wake.notify_one();
}

void PulseOutput::stop(void)
{
    {
        const std::scoped_lock guard(this->_lock);
        this->_queued.clear();
        this->_dropped = true;
    }
    this->_wake.notify_one();
}

std::unique_ptr<x::desktop::IAudioInput> x::desktop::create_audio_input(const x::desktop::AudioOptions& options,
    std::function<void(std::span<const std::int16_t>)> piece, std::string& error)
{
    const std::shared_ptr<void> stream = open_stream(options, PULSE_RECORD, error);

    if (!stream) return nullptr;
    return std::make_unique<PulseInput>(stream, static_cast<std::size_t>(options.rate / PIECES_PER_SECOND), std::move(piece));
}

std::unique_ptr<x::desktop::IAudioOutput> x::desktop::create_audio_output(const x::desktop::AudioOptions& options, std::string& error)
{
    std::shared_ptr<void> stream = open_stream(options, PULSE_PLAYBACK, error);

    if (!stream) return nullptr;
    return std::make_unique<PulseOutput>(std::move(stream), static_cast<std::size_t>(options.rate / PIECES_PER_SECOND));
}
