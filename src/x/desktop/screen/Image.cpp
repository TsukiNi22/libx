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
##  @file Image.cpp

File Description:
##  A picture in memory: PNG, JPEG, crop, masks, difference
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/screen/camera.hpp"
#include "x/desktop/screen/Image.hpp"
#include <algorithm>
#include <cstring>
#include <png.h>

#ifdef X_DESKTOP_HAS_TURBOJPEG
    #include <turbojpeg.h>
#endif
#ifdef X_DESKTOP_HAS_JPEG
    #include <jpeglib.h>
    #include <cstdlib>   // std::free
    #include <csetjmp>   // jmp_buf
    #include <cstdio>    // FILE, size_t: needed by jpeglib.h
#endif

//----------------------------------------------------------------//
/* DEFINE */
#define MAX_PIXELS 100000000LL // of a picture read or made

//----------------------------------------------------------------//
/* TOOLS */

// A picture whose pixels are all there
_nodiscard static bool whole(const x::desktop::Image& image)
{
    return !image.empty() && image.rgba.size() >= static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) * 4;
}

// The part of the area that is inside a picture of this size
_nodiscard static x::desktop::Rect inside(const x::desktop::Rect& area, const int width, const int height)
{
    return x::desktop::intersection(area, {0, 0, width, height});
}

#ifdef X_DESKTOP_HAS_JPEG
    struct JpegError {
        jpeg_error_mgr manager;
        std::jmp_buf back;
    };

    // The default one ends the process
    [[noreturn]] static void jpeg_failed(j_common_ptr common)
    {
        std::longjmp(reinterpret_cast<JpegError*>(common->err)->back, 1);
    }

    static void jpeg_silent(j_common_ptr common)
    {
        (void)common;
    }

    // line: width * 3 bytes. Nothing to destroy between setjmp and the end: longjmp is safe
    _cold static bool compress(const x::desktop::Image& image, const int quality, std::uint8_t* line, unsigned char** bytes, unsigned long* size)
    {
        jpeg_compress_struct jpeg = {};
        JpegError failure = {};

        jpeg.err = jpeg_std_error(&failure.manager);
        failure.manager.error_exit = &jpeg_failed;
        failure.manager.output_message = &jpeg_silent;
        if (setjmp(failure.back) != 0) {
            jpeg_destroy_compress(&jpeg);
            return false;
        }
        jpeg_create_compress(&jpeg);
        jpeg_mem_dest(&jpeg, bytes, size);
        jpeg.image_width = static_cast<JDIMENSION>(image.width);
        jpeg.image_height = static_cast<JDIMENSION>(image.height);
        jpeg.input_components = 3;
        jpeg.in_color_space = JCS_RGB;
        jpeg_set_defaults(&jpeg);
        jpeg_set_quality(&jpeg, quality, TRUE);
        jpeg_start_compress(&jpeg, TRUE);
        while (jpeg.next_scanline < jpeg.image_height) {
            const std::uint8_t* source = image.rgba.data() + static_cast<std::size_t>(jpeg.next_scanline) * image.width * 4;
            for (int i = 0; i < image.width; i++)
                std::memcpy(line + i * 3, source + i * 4, 3);
            JSAMPROW row = line;
            (void)jpeg_write_scanlines(&jpeg, &row, 1);
        }
        jpeg_finish_compress(&jpeg);
        jpeg_destroy_compress(&jpeg);
        return true;
    }
#endif

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::Rect x::desktop::intersection(const x::desktop::Rect& first, const x::desktop::Rect& second)
{
    // long long: an area given by a caller may overflow an int
    const long long left = std::max(first.x, second.x);
    const long long top = std::max(first.y, second.y);
    const long long right = std::min(static_cast<long long>(first.x) + first.width, static_cast<long long>(second.x) + second.width);
    const long long bottom = std::min(static_cast<long long>(first.y) + first.height, static_cast<long long>(second.y) + second.height);

    if (right <= left || bottom <= top) return {};
    return {static_cast<int>(left), static_cast<int>(top), static_cast<int>(right - left), static_cast<int>(bottom - top)};
}

x::desktop::Image x::desktop::black_image(const int width, const int height)
{
    x::desktop::Image image;

    if (width <= 0 || height <= 0 || static_cast<long long>(width) * height > MAX_PIXELS) return image;
    image.width = width;
    image.height = height;
    image.rgba.assign(static_cast<std::size_t>(width) * height * 4, 0);
    for (std::size_t i = 3; i < image.rgba.size(); i += 4)
        image.rgba[i] = 255;
    return image;
}

// Each pixel is the mean of the pixels it covers
x::desktop::Image x::desktop::resized(const x::desktop::Image& image, const int width, const int height)
{
    if (!whole(image)) return {};
    if (width == image.width && height == image.height) return image;

    x::desktop::Image result = x::desktop::black_image(width, height);
    if (result.empty()) return result;
    for (int y = 0; y < height; y++) {
        const long long top = static_cast<long long>(y) * image.height / height;
        const long long bottom = std::max(top + 1, static_cast<long long>(y + 1) * image.height / height);
        for (int x = 0; x < width; x++) {
            const long long left = static_cast<long long>(x) * image.width / width;
            const long long right = std::max(left + 1, static_cast<long long>(x + 1) * image.width / width);
            const long long count = (bottom - top) * (right - left);
            long long sum[4] = {0, 0, 0, 0};
            for (long long j = top; j < bottom; j++)
                for (long long i = left; i < right; i++)
                    for (int c = 0; c < 4; c++)
                        sum[c] += image.rgba[static_cast<std::size_t>((j * image.width + i) * 4 + c)];
            for (int c = 0; c < 4; c++)
                result.rgba[(static_cast<std::size_t>(y) * width + x) * 4 + c] = static_cast<std::uint8_t>(sum[c] / count);
        }
    }
    return result;
}

x::desktop::Image x::desktop::crop(const x::desktop::Image& image, const x::desktop::Rect& area)
{
    if (!whole(image)) return {};

    const x::desktop::Rect part = inside(area, image.width, image.height);
    x::desktop::Image result = x::desktop::black_image(part.width, part.height);
    for (int y = 0; y < result.height; y++)
        std::memcpy(result.rgba.data() + static_cast<std::size_t>(y) * result.width * 4,
            image.rgba.data() + (static_cast<std::size_t>(part.y + y) * image.width + part.x) * 4, static_cast<std::size_t>(result.width) * 4);
    return result;
}

x::desktop::Image x::desktop::scaled(const x::desktop::Image& image, const int maxSide)
{
    const int side = std::max(image.width, image.height);

    if (!whole(image) || maxSide <= 0 || side <= maxSide) return image;
    return x::desktop::resized(image, std::max(1, static_cast<int>(static_cast<long long>(image.width) * maxSide / side)),
        std::max(1, static_cast<int>(static_cast<long long>(image.height) * maxSide / side)));
}

x::desktop::Image x::desktop::masked(x::desktop::Image image, const std::vector<x::desktop::Rect>& areas)
{
    if (!whole(image)) return image;
    for (const x::desktop::Rect& area: areas) {
        const x::desktop::Rect part = inside(area, image.width, image.height);
        for (int y = part.y; y < part.y + part.height; y++) {
            for (int x = part.x; x < part.x + part.width; x++) {
                std::uint8_t* pixel = image.rgba.data() + (static_cast<std::size_t>(y) * image.width + x) * 4;
                pixel[0] = 0;
                pixel[1] = 0;
                pixel[2] = 0;
                pixel[3] = 255;
            }
        }
    }
    return image;
}

double x::desktop::difference(const x::desktop::Image& before, const x::desktop::Image& after, x::desktop::Rect* where)
{
    if (where != nullptr) *where = {};
    if (!whole(before) && !whole(after)) return 0.0;
    if (before.width != after.width || before.height != after.height || !whole(before) || !whole(after)) {
        if (where != nullptr) *where = {0, 0, after.width, after.height};
        return 1.0;
    }

    int left = after.width;
    int top = after.height;
    int right = 0;
    int bottom = 0;
    long long changed = 0;
    for (int y = 0; y < after.height; y++) {
        for (int x = 0; x < after.width; x++) {
            const std::size_t at = (static_cast<std::size_t>(y) * after.width + x) * 4;
            if (std::memcmp(before.rgba.data() + at, after.rgba.data() + at, 4) == 0) continue;
            changed++;
            left = std::min(left, x);
            top = std::min(top, y);
            right = std::max(right, x + 1);
            bottom = std::max(bottom, y + 1);
        }
    }
    if (changed != 0 && where != nullptr) *where = {left, top, right - left, bottom - top};
    return static_cast<double>(changed) / (static_cast<double>(after.width) * after.height);
}

std::string x::desktop::png(const x::desktop::Image& image, const int maxSide)
{
    if (!whole(image)) return "";
    if (maxSide > 0 && std::max(image.width, image.height) > maxSide) return x::desktop::png(x::desktop::scaled(image, maxSide));

    png_image png = {};
    png.version = PNG_IMAGE_VERSION;
    png.width = static_cast<png_uint_32>(image.width);
    png.height = static_cast<png_uint_32>(image.height);
    png.format = PNG_FORMAT_RGBA;

    png_alloc_size_t size = 0;
    if (!png_image_write_to_memory(&png, nullptr, &size, 0, image.rgba.data(), 0, nullptr)) return "";
    std::string bytes(size, '\0');
    if (!png_image_write_to_memory(&png, bytes.data(), &size, 0, image.rgba.data(), 0, nullptr)) return "";
    bytes.resize(size);
    return bytes;
}

std::optional<x::desktop::Image> x::desktop::read_png(std::string_view bytes)
{
    png_image png = {};

    png.version = PNG_IMAGE_VERSION;
    if (bytes.empty() || !png_image_begin_read_from_memory(&png, bytes.data(), bytes.size())) return std::nullopt;
    // Checked before the pixels are allocated
    if (static_cast<long long>(png.width) * static_cast<long long>(png.height) > MAX_PIXELS) {
        png_image_free(&png);
        return std::nullopt;
    }
    png.format = PNG_FORMAT_RGBA;

    x::desktop::Image image = x::desktop::black_image(static_cast<int>(png.width), static_cast<int>(png.height));
    if (image.empty() || !png_image_finish_read(&png, nullptr, image.rgba.data(), 0, nullptr)) {
        png_image_free(&png);
        return std::nullopt;
    }
    return image;
}

std::string x::desktop::jpeg(const x::desktop::Image& image, const int quality, const int maxSide)
{
    #if defined(X_DESKTOP_HAS_TURBOJPEG)
        if (!whole(image)) return "";
        if (maxSide > 0 && std::max(image.width, image.height) > maxSide) return x::desktop::jpeg(x::desktop::scaled(image, maxSide), quality);

        const tjhandle handle = tjInitCompress();
        unsigned char* bytes = nullptr;
        unsigned long size = 0;
        std::string result;
        if (handle == nullptr) return result;
        if (tjCompress2(handle, image.rgba.data(), image.width, 0, image.height, TJPF_RGBA, &bytes, &size, TJSAMP_420,
                std::clamp(quality, 1, 100), TJFLAG_ACCURATEDCT) == 0)
            result.assign(reinterpret_cast<const char*>(bytes), size);
        tjFree(bytes); // allocated by tjCompress2
        (void)tjDestroy(handle);
        return result;
    #elif defined(X_DESKTOP_HAS_JPEG)
        if (!whole(image)) return "";
        if (maxSide > 0 && std::max(image.width, image.height) > maxSide) return x::desktop::jpeg(x::desktop::scaled(image, maxSide), quality);

        std::vector<std::uint8_t> line(static_cast<std::size_t>(image.width) * 3);
        unsigned char* bytes = nullptr;
        unsigned long size = 0;
        std::string result;
        if (compress(image, std::clamp(quality, 1, 100), line.data(), &bytes, &size))
            result.assign(reinterpret_cast<const char*>(bytes), size);
        std::free(bytes); // allocated by jpeg_mem_dest
        return result;
    #else
        (void)image;
        (void)quality;
        (void)maxSide;
        return ""; // built without libjpeg
    #endif
}
