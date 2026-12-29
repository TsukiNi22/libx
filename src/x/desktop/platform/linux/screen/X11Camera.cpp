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
##  @file X11Camera.cpp

File Description:
##  Pictures of an X11 screen: XGetImage, the monitors of XRandR
\**************************************************************/

#define _Attribute
#define _Encapsulation
#define _Exception
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/screen/backends.hpp"
#include "x/desktop/platform/linux/x11.hpp"
#include <cstring>
#include <bit>

//----------------------------------------------------------------//
/* STRUCT */

// XRRMonitorInfo, part of the ABI of libXrandr 1.5: built without its headers
struct RandrMonitor {
    Atom name;
    int primary;
    int automatic;
    int noutput;
    int x;
    int y;
    int width;
    int height;
    int mwidth;
    int mheight;
    XID* outputs;
};

struct RandrLibrary {
    utils::encapsulation::SharedObject object{"libXrandr.so.2"};
    RandrMonitor* (*monitors)(Display*, Window, int, int*) = object.loadFunction<RandrMonitor* (*)(Display*, Window, int, int*)>("XRRGetMonitors");
    void (*freeMonitors)(RandrMonitor*) = object.loadFunction<void (*)(RandrMonitor*)>("XRRFreeMonitors");
};

//----------------------------------------------------------------//
/* CLASS */

class X11Camera final: public x::desktop::ICamera {
    private:
        std::unique_ptr<x::desktop::X11Display> _display;
        utils::encapsulation::SharedObject _xlib{"libX11.so.6"};
        decltype(&::XGetImage) _getImage = _xlib.loadFunction<decltype(&::XGetImage)>("XGetImage");
        const RandrLibrary* _randr = nullptr; // kept loaded; nullptr: one monitor, the whole screen
        x::desktop::WindowFrames _frames;

        // ---------- Pre-Function -------- //
        _nodiscard x::desktop::Size size_(void) const; // of the root window

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Monitor> monitors(void) override;
        _nodiscard std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) override;

        // ------------ Function ---------- //
        _nodiscard std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) override;
        _nodiscard std::string name(void) const override                                                        {return "x11";};

        // ---------- Constructor --------- //
        X11Camera(std::unique_ptr<x::desktop::X11Display> display, const x::desktop::WindowsOptions& windows);
};

//----------------------------------------------------------------//
/* TOOLS */

// The 8 highest bits of a channel of a pixel
_hot static std::uint8_t channel(const unsigned long pixel, const unsigned long mask)
{
    if (mask == 0) return 0;

    const int shift = std::countr_zero(mask);
    const unsigned long maximum = mask >> shift;
    return static_cast<std::uint8_t>((((pixel & mask) >> shift) * 255) / maximum);
}

_hot static x::desktop::Image converted(XImage* source)
{
    x::desktop::Image image = x::desktop::black_image(source->width, source->height);
    const bool direct = source->bits_per_pixel == 32 && source->byte_order == LSBFirst && source->red_mask == 0xff0000
        && source->green_mask == 0x00ff00 && source->blue_mask == 0x0000ff;

    if (image.empty()) return image;
    for (int y = 0; y < image.height; y++) {
        const char* line = source->data + static_cast<std::size_t>(y) * source->bytes_per_line;
        std::uint8_t* out = image.rgba.data() + static_cast<std::size_t>(y) * image.width * 4;
        for (int x = 0; x < image.width; x++, out += 4) {
            if (direct) {
                out[0] = static_cast<std::uint8_t>(line[x * 4 + 2]);
                out[1] = static_cast<std::uint8_t>(line[x * 4 + 1]);
                out[2] = static_cast<std::uint8_t>(line[x * 4]);
            } else {
                const unsigned long pixel = XGetPixel(source, x, y);
                out[0] = channel(pixel, source->red_mask);
                out[1] = channel(pixel, source->green_mask);
                out[2] = channel(pixel, source->blue_mask);
            }
        }
    }
    return image;
}

//----------------------------------------------------------------//
/* FUNCTION */

X11Camera::X11Camera(std::unique_ptr<x::desktop::X11Display> display, const x::desktop::WindowsOptions& windows):
    _display{std::move(display)}, _frames{windows}
{
    try {
        this->_randr = &x::desktop::kept_library<RandrLibrary>();
    } catch (const utils::exception::IException&) {
        this->_randr = nullptr;
    }
}

std::optional<x::desktop::Rect> X11Camera::frameOf(const std::uint64_t id, std::string& error)
{
    const std::optional<x::desktop::Rect> frame = this->_frames.of(id, error);
    XWindowAttributes attributes = {};

    if (!frame) return std::nullopt;
    // At the place of a minimized window, or of one of another workspace, the screen shows something else
    if (this->_display->x().getWindowAttributes(this->_display->get(), static_cast<Window>(id), &attributes) == 0 || attributes.map_state != IsViewable) {
        error = "the window is not shown";
        return std::nullopt;
    }
    return frame;
}

x::desktop::Size X11Camera::size_(void) const
{
    XWindowAttributes attributes = {};

    if (this->_display->x().getWindowAttributes(this->_display->get(), this->_display->root(), &attributes) == 0) return {};
    return {attributes.width, attributes.height};
}

std::vector<x::desktop::Monitor> X11Camera::monitors(void)
{
    std::vector<x::desktop::Monitor> monitors;
    int count = 0;

    if (this->_randr) {
        RandrMonitor* found = this->_randr->monitors(this->_display->get(), this->_display->root(), 1, &count);
        for (int i = 0; found != nullptr && i < count; i++) {
            char* name = this->_display->x().getAtomName(this->_display->get(), found[i].name);
            monitors.push_back({name != nullptr ? name : "", {found[i].x, found[i].y, found[i].width, found[i].height}, 1.0, found[i].primary != 0});
            if (name != nullptr) (void)this->_display->x().free(name);
        }
        if (found != nullptr) this->_randr->freeMonitors(found);
    }
    if (!monitors.empty()) return monitors;

    const x::desktop::Size size = this->size_();
    if (size.width > 0) monitors.push_back({"screen", {0, 0, size.width, size.height}, 1.0, true});
    return monitors;
}

std::optional<x::desktop::Image> X11Camera::capture(const x::desktop::Rect& area, std::string& error)
{
    const x::desktop::Size size = this->size_();
    // XGetImage fails outside of the root window
    const x::desktop::Rect part = x::desktop::intersection(area, {0, 0, size.width, size.height});

    if (part.width <= 0) {
        error = "the area is outside of the screen";
        return std::nullopt;
    }

    XImage* source = this->_getImage(this->_display->get(), this->_display->root(), part.x, part.y,
        static_cast<unsigned int>(part.width), static_cast<unsigned int>(part.height), AllPlanes, ZPixmap);
    if (source == nullptr) {
        error = "the X server gave no picture";
        return std::nullopt;
    }

    x::desktop::Image canvas = x::desktop::black_image(area.width, area.height);
    x::desktop::paste_image(canvas, converted(source), {part.x - area.x, part.y - area.y, part.width, part.height});
    (void)XDestroyImage(source);
    return canvas;
}

std::unique_ptr<x::desktop::ICamera> x::desktop::create_x11_camera(const x::desktop::ScreenOptions& options, std::string& error)
{
    std::unique_ptr<x::desktop::X11Display> display = std::make_unique<x::desktop::X11Display>(error);

    if (!display->isOpen()) return nullptr;
    try {
        return std::make_unique<X11Camera>(std::move(display), x::desktop::WindowsOptions{options.session, options.shell});
    } catch (const utils::exception::IException&) {
        error = "libX11 has no XGetImage";
        return nullptr;
    }
}
