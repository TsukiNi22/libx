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
##  @file compose.cpp

File Description:
##  Screens: the masks on every picture, areas, monitors, window frames
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/screen/camera.hpp"
#include <algorithm>
#include <charconv>
#include <cstring>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define MAX_PIXELS 100000000LL // of one picture

//----------------------------------------------------------------//
/* CLASS */

// Every picture of a camera goes out through the masks
class MaskedScreen final: public x::desktop::IScreen {
    private:
        std::unique_ptr<x::desktop::ICamera> _camera;
        std::function<std::vector<x::desktop::Rect>(void)> _masks;
        mutable std::mutex _lock; // a connection to a display is used by one thread at a time
        std::string _error;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::desktop::Image> grab_(const x::desktop::Rect& area);

        // ------------ Function ---------- //
        _nodiscard std::vector<x::desktop::Rect> masksNow_(void) const {return this->_masks ? this->_masks() : std::vector<x::desktop::Rect>{};};

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Monitor> monitors(void) override;
        _nodiscard std::optional<x::desktop::Image> grab(const x::desktop::Rect& area) override;
        _nodiscard std::optional<x::desktop::Image> grabWindow(const std::uint64_t id) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return this->_camera->name();};
        _nodiscard std::string error(void) const override
        {
            const std::scoped_lock guard(this->_lock);
            return this->_error;
        };

        // ---------- Constructor --------- //
        MaskedScreen(std::unique_ptr<x::desktop::ICamera> camera, std::function<std::vector<x::desktop::Rect>(void)> masks):
            _camera{std::move(camera)}, _masks{std::move(masks)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

// The next number of a PPM header, comments skipped. -1: none
_nodiscard static int ppm_number(std::string_view bytes, std::size_t& at)
{
    int value = -1;

    while (at < bytes.size()) {
        if (bytes[at] == '#') {
            while (at < bytes.size() && bytes[at] != '\n')
                at++;
            continue;
        }
        if (bytes[at] != ' ' && bytes[at] != '\t' && bytes[at] != '\r' && bytes[at] != '\n') break;
        at++;
    }

    const std::from_chars_result result = std::from_chars(bytes.data() + at, bytes.data() + bytes.size(), value);
    if (result.ec != std::errc{}) return -1;
    at = static_cast<std::size_t>(result.ptr - bytes.data());
    return value;
}

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::Rect x::desktop::bounds(const std::vector<x::desktop::Monitor>& monitors)
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    bool first = true;

    for (const x::desktop::Monitor& monitor: monitors) {
        const x::desktop::Rect& frame = monitor.frame;
        if (frame.width <= 0 || frame.height <= 0) continue;
        left = first ? frame.x : std::min(left, frame.x);
        top = first ? frame.y : std::min(top, frame.y);
        right = first ? frame.x + frame.width : std::max(right, frame.x + frame.width);
        bottom = first ? frame.y + frame.height : std::max(bottom, frame.y + frame.height);
        first = false;
    }
    return {left, top, right - left, bottom - top};
}

void x::desktop::paste_image(x::desktop::Image& canvas, const x::desktop::Image& part, const x::desktop::Rect& where)
{
    const x::desktop::Rect visible = x::desktop::intersection(where, {0, 0, canvas.width, canvas.height});

    if (visible.width <= 0) return;

    const x::desktop::Image sized = x::desktop::resized(part, where.width, where.height);
    if (sized.empty()) return;
    for (int y = 0; y < visible.height; y++)
        std::memcpy(canvas.rgba.data() + (static_cast<std::size_t>(visible.y + y) * canvas.width + visible.x) * 4,
            sized.rgba.data() + (static_cast<std::size_t>(visible.y - where.y + y) * sized.width + (visible.x - where.x)) * 4,
            static_cast<std::size_t>(visible.width) * 4);
}

std::optional<x::desktop::Image> x::desktop::read_ppm(std::string_view bytes)
{
    std::size_t at = 2;

    if (!bytes.starts_with("P6")) return std::nullopt;

    const int width = ppm_number(bytes, at);
    const int height = ppm_number(bytes, at);
    const int depth = ppm_number(bytes, at);
    if (width <= 0 || height <= 0 || depth != 255 || static_cast<long long>(width) * height > MAX_PIXELS) return std::nullopt;
    at++; // the one blank before the pixels
    if (at > bytes.size() || bytes.size() - at < static_cast<std::size_t>(width) * height * 3) return std::nullopt;

    x::desktop::Image image = x::desktop::black_image(width, height);
    for (std::size_t i = 0; i < static_cast<std::size_t>(width) * height; i++)
        std::memcpy(image.rgba.data() + i * 4, bytes.data() + at + i * 3, 3);
    return image;
}

std::optional<x::desktop::Rect> x::desktop::WindowFrames::of(const std::uint64_t id, std::string& error)
{
    if (!this->_windows) this->_windows = x::desktop::create_windows(this->_options, error);
    if (!this->_windows) return std::nullopt;

    const std::optional<x::desktop::WindowInfo> info = this->_windows->info(id);
    if (!info) {
        error = "no window with this id";
        return std::nullopt;
    }
    if (info->frame.width <= 0 || info->frame.height <= 0) {
        error = "the window has no frame on the screen";
        return std::nullopt;
    }
    return info->frame;
}

std::unique_ptr<x::desktop::IScreen> x::desktop::create_masked_screen(std::unique_ptr<x::desktop::ICamera> camera,
    std::function<std::vector<x::desktop::Rect>(void)> masks)
{
    if (!camera) return nullptr;
    return std::make_unique<MaskedScreen>(std::move(camera), std::move(masks));
}

std::optional<x::desktop::Image> MaskedScreen::grab_(const x::desktop::Rect& area)
{
    x::desktop::Rect target = area;

    if (target.width <= 0 || target.height <= 0) target = x::desktop::bounds(this->_camera->monitors());
    if (target.width <= 0 || target.height <= 0) {
        this->_error = "no monitor";
        return std::nullopt;
    }
    if (static_cast<long long>(target.width) * target.height > MAX_PIXELS) {
        this->_error = "the area is too large";
        return std::nullopt;
    }

    // Asked before and after: what moved while the picture was taken stays hidden
    std::vector<x::desktop::Rect> masks = this->masksNow_();
    std::optional<x::desktop::Image> image = this->_camera->capture(target, this->_error);
    if (!image) return std::nullopt;
    for (const x::desktop::Rect& mask: this->masksNow_())
        masks.push_back(mask);

    // A picture of another size would get its masks at the wrong place: it does not go out
    if (image->width != target.width || image->height != target.height) {
        this->_error = "the picture has not the size of the area";
        return std::nullopt;
    }
    for (x::desktop::Rect& mask: masks) {
        mask.x -= target.x;
        mask.y -= target.y;
    }
    return x::desktop::masked(std::move(*image), masks);
}

std::vector<x::desktop::Monitor> MaskedScreen::monitors(void)
{
    const std::scoped_lock guard(this->_lock);
    const std::shared_ptr<void> scope = this->_camera->scope();

    return this->_camera->monitors();
}

std::optional<x::desktop::Image> MaskedScreen::grab(const x::desktop::Rect& area)
{
    const std::scoped_lock guard(this->_lock);
    const std::shared_ptr<void> scope = this->_camera->scope();

    this->_error.clear();
    return this->grab_(area);
}

std::optional<x::desktop::Image> MaskedScreen::grabWindow(const std::uint64_t id)
{
    const std::scoped_lock guard(this->_lock);
    const std::shared_ptr<void> scope = this->_camera->scope();

    this->_error.clear();

    const std::optional<x::desktop::Rect> frame = this->_camera->frameOf(id, this->_error);
    // An empty frame would mean every monitor
    if (!frame || frame->width <= 0 || frame->height <= 0) {
        if (this->_error.empty()) this->_error = "the window has no frame on the screen";
        return std::nullopt;
    }
    return this->grab_(*frame);
}
