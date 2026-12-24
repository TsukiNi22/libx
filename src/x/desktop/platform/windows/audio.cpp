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
##  Sound through WASAPI, shared with the other programs
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#define _Attribute
// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/worker.hpp"
#include "x/desktop/audio/audio.hpp"
#include <condition_variable>
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <algorithm>
#include <utility>                // std::exchange
#include <thread>
#include <vector>
#include <future>
#include <mutex>
#include <deque>

//----------------------------------------------------------------//
/* DEFINE */

#define PIECES_PER_SECOND 50 // 20 ms each
#define BUFFER_100NS 2000000 // 200 ms of the device buffer
#define QUEUED_PIECES 5 // written ahead when playing: what stop() cannot drop for sure
#define WAIT_MS 5
#define LOWEST_RATE 8000
#define HIGHEST_RATE 48000

//----------------------------------------------------------------//
/* STRUCT */

// The default device opened for one direction, all of it of one thread
struct Stream {
    x::desktop::Com<IAudioClient> client;
    x::desktop::Com<IAudioCaptureClient> capture;
    x::desktop::Com<IAudioRenderClient> render;
    UINT32 frames = 0; // of the buffer
};

//----------------------------------------------------------------//
/* TOOLS */

// False: no device, or it was refused (a privacy setting for the microphone)
_cold static bool open_stream(const int rate, const EDataFlow direction, Stream& stream)
{
    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    IAudioClient* client = nullptr;
    WAVEFORMATEX format = {};

    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 1;
    format.nSamplesPerSec = static_cast<DWORD>(rate);
    format.wBitsPerSample = 16;
    format.nBlockAlign = 2;
    format.nAvgBytesPerSec = static_cast<DWORD>(rate) * 2;

    if (FAILED(::CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator),
            reinterpret_cast<void**>(&enumerator))))
        return false;
    const x::desktop::Com<IMMDeviceEnumerator> held_enumerator(enumerator);
    if (FAILED(enumerator->GetDefaultAudioEndpoint(direction, eConsole, &device))) return false;
    const x::desktop::Com<IMMDevice> held_device(device);
    if (FAILED(device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client)))) return false;
    stream.client.reset(client);

    // The system converts from and to the format of the device
    if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
            BUFFER_100NS, 0, &format, nullptr))
        || FAILED(client->GetBufferSize(&stream.frames)))
        return false;

    if (direction == eCapture) {
        IAudioCaptureClient* capture = nullptr;
        if (FAILED(client->GetService(__uuidof(IAudioCaptureClient), reinterpret_cast<void**>(&capture)))) return false;
        stream.capture.reset(capture);
    } else {
        IAudioRenderClient* render = nullptr;
        if (FAILED(client->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void**>(&render)))) return false;
        stream.render.reset(render);
    }
    return SUCCEEDED(client->Start());
}

//----------------------------------------------------------------//
/* CLASS */

class WasapiInput final: public x::desktop::IAudioInput {
    private:
        std::jthread _thread;

        // ---------- Pre-Function -------- //
        static void read_(const std::stop_token& stop, Stream& stream, const std::size_t samples,
            const std::function<void(std::span<const std::int16_t>)>& piece);

    public:
        // ---------- Constructor --------- //
        explicit WasapiInput(const int rate, std::function<void(std::span<const std::int16_t>)> piece, std::promise<bool> opened);
};

class WasapiOutput final: public x::desktop::IAudioOutput {
    private:
        std::deque<std::int16_t> _queued;
        bool _dropped = false;
        std::mutex _lock;
        std::condition_variable_any _wake;
        std::jthread _thread; // last: stopped before the rest goes

        // ---------- Pre-Function -------- //
        void write_(const std::stop_token& stop, Stream& stream, const std::size_t ahead);

    public:
        // ---------- Pre-Function -------- //
        void play(std::span<const std::int16_t> samples) override;
        void stop(void) override;

        // ---------- Constructor --------- //
        explicit WasapiOutput(const int rate, std::promise<bool> opened);
};

//----------------------------------------------------------------//
/* FUNCTION */

/* input */
void WasapiInput::read_(const std::stop_token& stop, Stream& stream, const std::size_t samples,
    const std::function<void(std::span<const std::int16_t>)>& piece)
{
    std::vector<std::int16_t> pending;

    while (!stop.stop_requested()) {
        UINT32 packet = 0;
        if (FAILED(stream.capture->GetNextPacketSize(&packet))) return; // the device is gone
        if (packet == 0) {
            ::Sleep(WAIT_MS);
            continue;
        }

        BYTE* data = nullptr;
        UINT32 frames = 0;
        DWORD flags = 0;
        if (FAILED(stream.capture->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) return;
        if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0) pending.insert(pending.end(), frames, 0);
        else pending.insert(pending.end(), reinterpret_cast<const std::int16_t*>(data), reinterpret_cast<const std::int16_t*>(data) + frames);
        (void)stream.capture->ReleaseBuffer(frames);

        std::size_t at = 0;
        for (; pending.size() - at >= samples && !stop.stop_requested(); at += samples)
            if (piece) piece(std::span<const std::int16_t>(pending.data() + at, samples));
        pending.erase(pending.begin(), pending.begin() + static_cast<std::ptrdiff_t>(at));
    }
}

WasapiInput::WasapiInput(const int rate, std::function<void(std::span<const std::int16_t>)> piece, std::promise<bool> opened)
{
    this->_thread = std::jthread([rate, piece = std::move(piece), opened = std::move(opened)](const std::stop_token stop) mutable {
        const bool started = SUCCEEDED(::CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        {
            Stream stream; // released before COM is
            const bool done = open_stream(rate, eCapture, stream);
            opened.set_value(done);
            if (done) WasapiInput::read_(stop, stream, static_cast<std::size_t>(rate / PIECES_PER_SECOND), piece);
        }
        if (started) ::CoUninitialize();
    });
}

/* output */
void WasapiOutput::write_(const std::stop_token& stop, Stream& stream, const std::size_t ahead)
{
    while (!stop.stop_requested()) {
        UINT32 padding = 0;
        std::unique_lock guard(this->_lock);

        if (!this->_wake.wait(guard, stop, [this](void) {return this->_dropped || !this->_queued.empty();})) return;
        if (std::exchange(this->_dropped, false)) {
            (void)stream.client->Stop();
            (void)stream.client->Reset();
            (void)stream.client->Start();
        }
        if (FAILED(stream.client->GetCurrentPadding(&padding))) return;

        const std::size_t room = padding < ahead ? std::min<std::size_t>(ahead - padding, stream.frames - padding) : 0;
        const std::size_t count = std::min(this->_queued.size(), room);
        BYTE* data = nullptr;
        if (count > 0 && SUCCEEDED(stream.render->GetBuffer(static_cast<UINT32>(count), &data))) {
            const auto end = this->_queued.begin() + static_cast<std::ptrdiff_t>(count);
            (void)std::copy(this->_queued.begin(), end, reinterpret_cast<std::int16_t*>(data));
            this->_queued.erase(this->_queued.begin(), end);
            (void)stream.render->ReleaseBuffer(static_cast<UINT32>(count), 0);
        }
        guard.unlock();
        ::Sleep(WAIT_MS);
    }
}

WasapiOutput::WasapiOutput(const int rate, std::promise<bool> opened)
{
    this->_thread = std::jthread([this, rate, opened = std::move(opened)](const std::stop_token stop) mutable {
        const bool started = SUCCEEDED(::CoInitializeEx(nullptr, COINIT_MULTITHREADED));
        {
            Stream stream;
            const bool done = open_stream(rate, eRender, stream);
            opened.set_value(done);
            if (done) this->write_(stop, stream, static_cast<std::size_t>(rate / PIECES_PER_SECOND * QUEUED_PIECES));
        }
        if (started) ::CoUninitialize();
    });
}

void WasapiOutput::play(std::span<const std::int16_t> samples)
{
    {
        const std::scoped_lock guard(this->_lock);
        this->_queued.insert(this->_queued.end(), samples.begin(), samples.end());
    }
    this->_wake.notify_one();
}

void WasapiOutput::stop(void)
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
    error.clear();
    if (options.rate < LOWEST_RATE || options.rate > HIGHEST_RATE) {
        error = "the rate of a sound is between 8000 and 48000";
        return nullptr;
    }

    std::promise<bool> opened;
    std::future<bool> done = opened.get_future();
    std::unique_ptr<WasapiInput> input = std::make_unique<WasapiInput>(options.rate, std::move(piece), std::move(opened));
    if (!done.get()) {
        error = "no microphone: none plugged in, or refused by the privacy settings";
        return nullptr;
    }
    return input;
}

std::unique_ptr<x::desktop::IAudioOutput> x::desktop::create_audio_output(const x::desktop::AudioOptions& options, std::string& error)
{
    error.clear();
    if (options.rate < LOWEST_RATE || options.rate > HIGHEST_RATE) {
        error = "the rate of a sound is between 8000 and 48000";
        return nullptr;
    }

    std::promise<bool> opened;
    std::future<bool> done = opened.get_future();
    std::unique_ptr<WasapiOutput> output = std::make_unique<WasapiOutput>(options.rate, std::move(opened));
    if (!done.get()) {
        error = "no sound output";
        return nullptr;
    }
    return output;
}
