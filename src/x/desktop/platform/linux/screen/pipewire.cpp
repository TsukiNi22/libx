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
##  @file pipewire.cpp

File Description:
##  The streams of a ScreenCast session, their last picture
\**************************************************************/

#ifdef X_DESKTOP_PIPEWIRE

    #define _Attribute
    #define _Encapsulation
    #define _Exception
    #include <utils/utils.hpp>
    #include "x/desktop/platform/linux/screen/pipewire.hpp"
    #include "x/desktop/screen/camera.hpp"
    #include <condition_variable>
    #include <algorithm>
    #include <unistd.h>
    #include <mutex>
    #ifdef __clang__
        // The macros of SPA
        #pragma clang diagnostic ignored "-Wc99-extensions"
        #pragma clang diagnostic ignored "-Wgnu-statement-expression-from-macro-expansion"
    #endif
    #include <spa/param/video/format-utils.h>
    #include <pipewire/pipewire.h>

    //----------------------------------------------------------------//
    /* DEFINE */
    #define FIRST_FRAME std::chrono::seconds(5)
    #define NEXT_FRAME std::chrono::milliseconds(80) // a change is sent within this time
    #define FRAME_RATE 30 // pictures a second at most
    #define MAX_SIDE 16384 // pixels

    //----------------------------------------------------------------//
    /* STRUCT */

    struct PipeWireLibrary {
        utils::encapsulation::SharedObject object{"libpipewire-0.3.so.0"};

        template<typename Fn>
        Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

        decltype(&::pw_init) init = load<decltype(&::pw_init)>("pw_init");
        decltype(&::pw_thread_loop_new) loopNew = load<decltype(&::pw_thread_loop_new)>("pw_thread_loop_new");
        decltype(&::pw_thread_loop_get_loop) loopGet = load<decltype(&::pw_thread_loop_get_loop)>("pw_thread_loop_get_loop");
        decltype(&::pw_thread_loop_start) loopStart = load<decltype(&::pw_thread_loop_start)>("pw_thread_loop_start");
        decltype(&::pw_thread_loop_stop) loopStop = load<decltype(&::pw_thread_loop_stop)>("pw_thread_loop_stop");
        decltype(&::pw_thread_loop_lock) loopLock = load<decltype(&::pw_thread_loop_lock)>("pw_thread_loop_lock");
        decltype(&::pw_thread_loop_unlock) loopUnlock = load<decltype(&::pw_thread_loop_unlock)>("pw_thread_loop_unlock");
        decltype(&::pw_thread_loop_destroy) loopDestroy = load<decltype(&::pw_thread_loop_destroy)>("pw_thread_loop_destroy");
        decltype(&::pw_context_new) contextNew = load<decltype(&::pw_context_new)>("pw_context_new");
        decltype(&::pw_context_connect_fd) contextConnect = load<decltype(&::pw_context_connect_fd)>("pw_context_connect_fd");
        decltype(&::pw_context_destroy) contextDestroy = load<decltype(&::pw_context_destroy)>("pw_context_destroy");
        decltype(&::pw_core_disconnect) coreDisconnect = load<decltype(&::pw_core_disconnect)>("pw_core_disconnect");
        decltype(&::pw_properties_new) propertiesNew = load<decltype(&::pw_properties_new)>("pw_properties_new");
        decltype(&::pw_stream_new) streamNew = load<decltype(&::pw_stream_new)>("pw_stream_new");
        decltype(&::pw_stream_add_listener) streamListen = load<decltype(&::pw_stream_add_listener)>("pw_stream_add_listener");
        decltype(&::pw_stream_connect) streamConnect = load<decltype(&::pw_stream_connect)>("pw_stream_connect");
        decltype(&::pw_stream_update_params) streamUpdate = load<decltype(&::pw_stream_update_params)>("pw_stream_update_params");
        decltype(&::pw_stream_dequeue_buffer) dequeue = load<decltype(&::pw_stream_dequeue_buffer)>("pw_stream_dequeue_buffer");
        decltype(&::pw_stream_queue_buffer) queue = load<decltype(&::pw_stream_queue_buffer)>("pw_stream_queue_buffer");
        decltype(&::pw_stream_destroy) streamDestroy = load<decltype(&::pw_stream_destroy)>("pw_stream_destroy");
    };

    // What the callbacks of a stream write, on the thread of the loop
    struct CastSource {
        const PipeWireLibrary* library = nullptr;
        pw_stream* stream = nullptr;
        spa_hook listener = {};
        spa_video_info_raw format = {};
        std::mutex lock;
        std::condition_variable arrived;
        x::desktop::Image latest;
        bool fresh = false; // came since the last read
        bool failed = false;
    };

    struct x::desktop::CastStreams::Impl {
        const PipeWireLibrary* library = nullptr;
        pw_thread_loop* loop = nullptr;
        pw_context* context = nullptr;
        pw_core* core = nullptr;
        pw_stream_events events = {};
        bool open = false;
        std::vector<std::unique_ptr<CastSource>> sources;

        ~Impl()
        {
            if (this->loop != nullptr) this->library->loopStop(this->loop);
            for (const std::unique_ptr<CastSource>& source: this->sources)
                if (source->stream != nullptr) this->library->streamDestroy(source->stream);
            if (this->core != nullptr) (void)this->library->coreDisconnect(this->core);
            if (this->context != nullptr) this->library->contextDestroy(this->context);
            if (this->loop != nullptr) this->library->loopDestroy(this->loop);
        };
    };

    //----------------------------------------------------------------//
    /* TOOLS */

    // Loaded once, kept until the end of the process. nullptr: not installed
    _cold static const PipeWireLibrary* pipewire(void)
    {
        static const std::unique_ptr<PipeWireLibrary> loaded = [](void) -> std::unique_ptr<PipeWireLibrary> {
            try {
                std::unique_ptr<PipeWireLibrary> library = std::make_unique<PipeWireLibrary>();
                library->init(nullptr, nullptr);
                return library;
            } catch (const utils::exception::IException&) {
                return nullptr;
            }
        }();

        return loaded.get();
    }

    static void on_state_changed(void* data, enum pw_stream_state old, enum pw_stream_state state, const char* error)
    {
        CastSource* source = static_cast<CastSource*>(data);

        (void)old;
        (void)error;
        if (state != PW_STREAM_STATE_ERROR && state != PW_STREAM_STATE_UNCONNECTED) return;

        const std::scoped_lock guard(source->lock);
        source->failed = true;
        source->arrived.notify_all();
    }

    static void on_param_changed(void* data, std::uint32_t id, const spa_pod* param)
    {
        CastSource* source = static_cast<CastSource*>(data);
        std::uint32_t media = 0;
        std::uint32_t subtype = 0;
        std::uint8_t buffer[1024];
        spa_pod_builder builder = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
        const spa_pod* params[1];

        if (param == nullptr || id != SPA_PARAM_Format) return;
        if (spa_format_parse(param, &media, &subtype) < 0) return;
        if (media != SPA_MEDIA_TYPE_video || subtype != SPA_MEDIA_SUBTYPE_raw) return;
        if (spa_format_video_raw_parse(param, &source->format) < 0) return;

        // Shared memory only: no GPU buffer to import
        params[0] = static_cast<const spa_pod*>(spa_pod_builder_add_object(&builder,
            SPA_TYPE_OBJECT_ParamBuffers, SPA_PARAM_Buffers,
            SPA_PARAM_BUFFERS_dataType, SPA_POD_CHOICE_FLAGS_Int((1 << SPA_DATA_MemPtr) | (1 << SPA_DATA_MemFd))));
        (void)source->library->streamUpdate(source->stream, params, 1);
    }

    static void on_process(void* data)
    {
        CastSource* source = static_cast<CastSource*>(data);
        pw_buffer* buffer = nullptr;

        // Only the newest one matters
        for (pw_buffer* next = source->library->dequeue(source->stream); next != nullptr; next = source->library->dequeue(source->stream)) {
            if (buffer != nullptr) (void)source->library->queue(source->stream, buffer);
            buffer = next;
        }
        if (buffer == nullptr) return;

        const spa_data& plane = buffer->buffer->datas[0];
        const int width = static_cast<int>(source->format.size.width);
        const int height = static_cast<int>(source->format.size.height);
        if (plane.data != nullptr && plane.chunk != nullptr && plane.chunk->size > 0 && !(plane.chunk->flags & SPA_CHUNK_FLAG_CORRUPTED)
            && width > 0 && height > 0 && width <= MAX_SIDE && height <= MAX_SIDE) {
            const std::size_t line = static_cast<std::size_t>(width) * 4;
            const std::size_t stride = plane.chunk->stride > 0 ? static_cast<std::size_t>(plane.chunk->stride) : line;
            const bool bgr = source->format.format == SPA_VIDEO_FORMAT_BGRx || source->format.format == SPA_VIDEO_FORMAT_BGRA;
            x::desktop::Image image = x::desktop::black_image(width, height);

            if (!image.empty() && plane.chunk->offset + stride * (height - 1) + line <= plane.maxsize) {
                const std::uint8_t* pixels = static_cast<const std::uint8_t*>(plane.data) + plane.chunk->offset;
                for (int y = 0; y < height; y++) {
                    const std::uint8_t* in = pixels + static_cast<std::size_t>(y) * stride;
                    std::uint8_t* out = image.rgba.data() + static_cast<std::size_t>(y) * line;
                    for (int x = 0; x < width; x++, in += 4, out += 4) {
                        out[0] = in[bgr ? 2 : 0];
                        out[1] = in[1];
                        out[2] = in[bgr ? 0 : 2];
                    }
                }

                const std::scoped_lock guard(source->lock);
                source->latest = std::move(image);
                source->fresh = true;
                source->arrived.notify_all();
            }
        }
        (void)source->library->queue(source->stream, buffer);
    }

    //----------------------------------------------------------------//
    /* FUNCTION */

    x::desktop::CastStreams::CastStreams(const int fd, const std::vector<std::uint32_t>& nodes, std::string& error): _impl{std::make_unique<Impl>()}
    {
        Impl& impl = *this->_impl;
        bool taken = false;
        bool connected = !nodes.empty();

        impl.library = pipewire();
        if (impl.library == nullptr) error = "libpipewire-0.3 is not installed";
        if (impl.library != nullptr) impl.loop = impl.library->loopNew("libx-screen", nullptr);
        if (impl.loop != nullptr) impl.context = impl.library->contextNew(impl.library->loopGet(impl.loop), nullptr, 0);
        if (impl.context != nullptr && impl.library->loopStart(impl.loop) >= 0) {
            impl.events.version = PW_VERSION_STREAM_EVENTS;
            impl.events.state_changed = &on_state_changed;
            impl.events.param_changed = &on_param_changed;
            impl.events.process = &on_process;

            impl.library->loopLock(impl.loop);
            impl.core = impl.library->contextConnect(impl.context, fd, nullptr, 0); // takes the fd
            taken = impl.core != nullptr;
            for (std::size_t i = 0; impl.core != nullptr && i < nodes.size(); i++) {
                std::uint8_t buffer[1024];
                spa_pod_builder builder = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
                const spa_pod* params[1];
                spa_rectangle preferred = SPA_RECTANGLE(1920, 1080);
                spa_rectangle smallest = SPA_RECTANGLE(1, 1);
                spa_rectangle largest = SPA_RECTANGLE(MAX_SIDE, MAX_SIDE);
                spa_fraction variable = SPA_FRACTION(0, 1);
                spa_fraction rate = SPA_FRACTION(FRAME_RATE, 1);
                spa_fraction slowest = SPA_FRACTION(1, 1);

                impl.sources.push_back(std::make_unique<CastSource>());
                CastSource& source = *impl.sources.back();
                source.library = impl.library;
                source.stream = impl.library->streamNew(impl.core, "libx screen",
                    impl.library->propertiesNew(PW_KEY_MEDIA_TYPE, "Video", PW_KEY_MEDIA_CATEGORY, "Capture", PW_KEY_MEDIA_ROLE, "Screen", nullptr));
                if (source.stream == nullptr) {
                    connected = false;
                    break;
                }
                impl.library->streamListen(source.stream, &source.listener, &impl.events, &source);
                params[0] = static_cast<const spa_pod*>(spa_pod_builder_add_object(&builder,
                    SPA_TYPE_OBJECT_Format, SPA_PARAM_EnumFormat,
                    SPA_FORMAT_mediaType, SPA_POD_Id(SPA_MEDIA_TYPE_video),
                    SPA_FORMAT_mediaSubtype, SPA_POD_Id(SPA_MEDIA_SUBTYPE_raw),
                    SPA_FORMAT_VIDEO_format, SPA_POD_CHOICE_ENUM_Id(5, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRx, SPA_VIDEO_FORMAT_BGRA,
                        SPA_VIDEO_FORMAT_RGBx, SPA_VIDEO_FORMAT_RGBA),
                    SPA_FORMAT_VIDEO_size, SPA_POD_CHOICE_RANGE_Rectangle(&preferred, &smallest, &largest),
                    SPA_FORMAT_VIDEO_framerate, SPA_POD_Fraction(&variable),
                    SPA_FORMAT_VIDEO_maxFramerate, SPA_POD_CHOICE_RANGE_Fraction(&rate, &slowest, &rate)));
                connected = impl.library->streamConnect(source.stream, PW_DIRECTION_INPUT, nodes[i],
                    static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS), params, 1) >= 0 && connected;
            }
            impl.library->loopUnlock(impl.loop);
        }
        if (!taken) (void)::close(fd);
        impl.open = taken && connected;
        if (!impl.open && error.empty()) error = "PipeWire refused the screen streams";
    }

    x::desktop::CastStreams::~CastStreams() = default;

    // xstyle: ignore-next 2 CPP-SINGLE-STATEMENT (Impl is only known in this file)
    bool x::desktop::CastStreams::isOpen(void) const
    {
        return this->_impl->open;
    }

    bool x::desktop::CastStreams::failed(void) const
    {
        return std::ranges::any_of(this->_impl->sources, [](const std::unique_ptr<CastSource>& source) {
            const std::scoped_lock guard(source->lock);
            return source->failed;
        });
    }

    std::optional<x::desktop::Image> x::desktop::CastStreams::frame(const std::size_t index, std::string& error)
    {
        if (index >= this->_impl->sources.size()) return std::nullopt;

        CastSource& source = *this->_impl->sources[index];
        std::unique_lock guard(source.lock);
        // A screen that does not move sends nothing: the last picture is still the screen
        const std::chrono::milliseconds wait = source.latest.empty() ? std::chrono::milliseconds(FIRST_FRAME) : NEXT_FRAME;
        if (!source.fresh && !source.failed)
            (void)source.arrived.wait_for(guard, wait, [&source](void) {return source.fresh || source.failed;});
        if (source.failed || source.latest.empty()) {
            error = source.failed ? "the screen sharing was stopped" : "no picture from PipeWire";
            return std::nullopt;
        }
        source.fresh = false;
        return source.latest;
    }

#endif /* X_DESKTOP_PIPEWIRE */
