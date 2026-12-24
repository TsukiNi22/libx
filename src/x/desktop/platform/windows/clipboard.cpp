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
##  @file clipboard.cpp

File Description:
##  Clipboard of Windows
\**************************************************************/

#define WIN32_LEAN_AND_MEAN // xstyle: ignore CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/clipboard/IClipboard.hpp"
#include "x/desktop/clipboard/TextWatch.hpp"
#include "x/desktop/clipboard/content.hpp"
#include <windows.h>
#include <shellapi.h>
#include <wincodec.h>
#include <optional>
#include <cstring>
#include <thread>
#include <cwchar>

//----------------------------------------------------------------//
/* DEFINE */

#define OPEN_TRIES 20 // another program may hold the clipboard
#define WATCH_PERIOD std::chrono::milliseconds(300)

//----------------------------------------------------------------//
/* CLASS */

// The clipboard held open: one program at a time
class OpenedClipboard {
    private:
        bool _open = false;

    public:
        // ------------ Function ---------- //
        _nodiscard inline bool isOpen(void) const {return this->_open;};

        // ------------ Operator ---------- //
        OpenedClipboard& operator=(const OpenedClipboard&) = delete;

        // ---------- Constructor --------- //
        OpenedClipboard(void)
        {
            for (int i = 0; i < OPEN_TRIES && !this->_open; ++i) {
                this->_open = ::OpenClipboard(nullptr) != 0;
                if (!this->_open) std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        };
        OpenedClipboard(const OpenedClipboard&) = delete;

        // ----------- Destructor --------- //
        ~OpenedClipboard() noexcept {if (this->_open) (void)::CloseClipboard();};
};

class WinClipboard final: public x::desktop::IClipboard {
    private:
        const std::size_t _limit;
        x::desktop::TextWatch _watch;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> types(void) override;
        _nodiscard x::desktop::Clip read(std::string_view type, const std::size_t limit) override;
        bool write(std::string_view text) override;
        bool writePicture(std::string_view bytes, std::string_view type) override;
        void watch(std::function<void(const std::string&)> changed) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "win32";};

        // ---------- Constructor --------- //
        explicit WinClipboard(const std::size_t limit): _limit{limit} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static UINT png_format(void)
{
    static const UINT format = ::RegisterClipboardFormatW(L"PNG");

    return format;
}

// The bytes of a format of the opened clipboard, nullopt when it is not held
_cold static std::optional<std::string> bytes_of(const UINT format)
{
    const HANDLE handle = ::GetClipboardData(format);

    if (handle == nullptr) return std::nullopt;

    const void* data = ::GlobalLock(handle);
    if (data == nullptr) return std::nullopt;
    std::string bytes(static_cast<const char*>(data), ::GlobalSize(handle));
    (void)::GlobalUnlock(handle);
    return bytes;
}

// "file:///C:/a%20b", percent encoded UTF-8
_cold static std::string uri_of(const std::wstring& path)
{
    static constexpr char DIGITS[] = "0123456789ABCDEF";
    std::string uri = "file:///";

    for (const char c: x::desktop::from_wide(path)) {
        const unsigned char byte = static_cast<unsigned char>(c);
        if (c == '\\') uri += '/';
        else if (byte > 0x20 && byte < 0x7F && c != '%' && c != '#' && c != '?') uri += c;
        else uri += {'%', DIGITS[byte >> 4], DIGITS[byte & 0xF]};
    }
    return uri;
}

// Windows ends the lines of a text with CR LF, the programs of x with LF
_cold static std::string lf_of(std::string_view text)
{
    std::string result;

    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i)
        if (text[i] != '\r' || i + 1 == text.size() || text[i + 1] != '\n') result += text[i];
    return result;
}

_cold static std::string crlf_of(std::string_view text)
{
    std::string result;

    result.reserve(text.size());
    for (const char c: text) {
        if (c == '\n' && !result.ends_with('\r')) result += '\r';
        result += c;
    }
    return result;
}

// A DIB is a bitmap file without its file header
_cold static std::string bitmap_of(const std::string& dib)
{
    BITMAPFILEHEADER file = {};
    BITMAPINFOHEADER info = {};

    if (dib.size() < sizeof(info)) return "";
    std::memcpy(&info, dib.data(), sizeof(info));
    const DWORD colors = info.biClrUsed != 0 ? info.biClrUsed : info.biBitCount <= 8 ? 1u << info.biBitCount : 0u;
    const DWORD masks = info.biCompression == BI_BITFIELDS && info.biSize == sizeof(info) ? 12u : 0u;
    file.bfType = 0x4D42; // "BM"
    file.bfSize = static_cast<DWORD>(sizeof(file) + dib.size());
    file.bfOffBits = static_cast<DWORD>(sizeof(file) + info.biSize + masks + colors * sizeof(RGBQUAD));
    return std::string(reinterpret_cast<const char*>(&file), sizeof(file)) + dib;
}

// The memory of the clipboard holding bytes, nullptr: none left
_cold static HGLOBAL global_of(std::string_view bytes)
{
    const HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (memory == nullptr) return nullptr;

    void* data = ::GlobalLock(memory);
    if (data == nullptr) {
        (void)::GlobalFree(memory);
        return nullptr;
    }
    std::memcpy(data, bytes.data(), bytes.size());
    (void)::GlobalUnlock(memory);
    return memory;
}

template<typename Interface>
static void release(Interface*& held)
{
    if (held != nullptr) (void)held->Release();
    held = nullptr;
}

// The DIB (32 bits, bottom up) most programs paste, decoded by WIC from any picture file. Empty: not a picture
_cold static std::string dib_of(std::string_view bytes)
{
    const HRESULT started = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED); // RPC_E_CHANGED_MODE: already set, fine
    IWICImagingFactory* factory = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICBitmapSource* source = nullptr;
    UINT width = 0;
    UINT height = 0;
    std::string dib;

    if (SUCCEEDED(::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, reinterpret_cast<void**>(&factory)))
        && SUCCEEDED(factory->CreateStream(&stream))
        && SUCCEEDED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data())), static_cast<DWORD>(bytes.size())))
        && SUCCEEDED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnDemand, &decoder))
        && SUCCEEDED(decoder->GetFrame(0, &frame))
        && SUCCEEDED(::WICConvertBitmapSource(GUID_WICPixelFormat32bppBGRA, frame, &source))
        && SUCCEEDED(source->GetSize(&width, &height))
        && width > 0 && height > 0 && static_cast<unsigned long long>(width) * height <= 64ull * 1024 * 1024) { // a small file may hold a huge picture
        const std::size_t stride = static_cast<std::size_t>(width) * 4;
        std::string pixels(stride * height, '\0');

        if (SUCCEEDED(source->CopyPixels(nullptr, static_cast<UINT>(stride), static_cast<UINT>(pixels.size()), reinterpret_cast<BYTE*>(pixels.data())))) {
            BITMAPINFOHEADER info = {};

            info.biSize = sizeof(info);
            info.biWidth = static_cast<LONG>(width);
            info.biHeight = static_cast<LONG>(height);
            info.biPlanes = 1;
            info.biBitCount = 32;
            info.biCompression = BI_RGB;
            dib.assign(reinterpret_cast<const char*>(&info), sizeof(info));
            for (std::size_t row = height; row > 0; --row) dib.append(pixels, (row - 1) * stride, stride);
        }
    }
    release(source);
    release(frame);
    release(decoder);
    release(stream);
    release(factory);
    if (SUCCEEDED(started)) ::CoUninitialize();
    return dib;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<std::string> WinClipboard::types(void)
{
    const OpenedClipboard opened;
    std::vector<std::string> types;

    if (!opened.isOpen()) return types;
    if (::IsClipboardFormatAvailable(CF_HDROP)) types.emplace_back("text/uri-list");
    if (::IsClipboardFormatAvailable(png_format())) types.emplace_back("image/png");
    if (::IsClipboardFormatAvailable(CF_DIB)) types.emplace_back("image/bmp");
    if (::IsClipboardFormatAvailable(CF_UNICODETEXT)) types.emplace_back(X_CLIPBOARD_TEXT);
    return types;
}

x::desktop::Clip WinClipboard::read(std::string_view type, const std::size_t limit)
{
    const OpenedClipboard opened;
    std::optional<std::string> data;

    if (!opened.isOpen()) return {x::desktop::ClipStatus::Failed, ""};
    if (type == X_CLIPBOARD_TEXT) {
        if (const std::optional<std::string> wide = bytes_of(CF_UNICODETEXT)) {
            const wchar_t* text = reinterpret_cast<const wchar_t*>(wide->data());
            data = lf_of(x::desktop::from_wide(std::wstring_view(text, ::wcsnlen(text, wide->size() / sizeof(wchar_t)))));
        }
    } else if (type == "text/uri-list") {
        if (const HDROP drop = static_cast<HDROP>(::GetClipboardData(CF_HDROP))) {
            data = "";
            const UINT count = ::DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
            for (UINT i = 0; i < count; ++i) {
                std::wstring path(::DragQueryFileW(drop, i, nullptr, 0), L'\0');
                (void)::DragQueryFileW(drop, i, path.data(), static_cast<UINT>(path.size() + 1));
                *data += uri_of(path) + "\r\n";
            }
        }
    } else if (type == "image/png") {
        data = bytes_of(png_format());
    } else if (type == "image/bmp") {
        if (const std::optional<std::string> dib = bytes_of(CF_DIB)) data = bitmap_of(*dib);
    }

    if (!data) return {x::desktop::ClipStatus::Missing, ""};
    if (data->size() > limit) return {x::desktop::ClipStatus::TooBig, ""};
    return {x::desktop::ClipStatus::Ok, std::move(*data)};
}

bool WinClipboard::write(std::string_view text)
{
    if (text.empty() || text.size() > this->_limit) return false;

    const std::wstring wide = x::desktop::to_wide(crlf_of(text));
    const std::size_t size = (wide.size() + 1) * sizeof(wchar_t);
    const HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, size);
    if (memory == nullptr) return false;
    void* data = ::GlobalLock(memory);
    if (data != nullptr) {
        std::memcpy(data, wide.c_str(), size);
        (void)::GlobalUnlock(memory);
        this->_watch.wrote(lf_of(text)); // as the watch reads it back
        const OpenedClipboard opened;
        // The system owns the memory once taken
        if (opened.isOpen() && ::EmptyClipboard() && ::SetClipboardData(CF_UNICODETEXT, memory) != nullptr) return true;
    }
    (void)::GlobalFree(memory);
    return false;
}

bool WinClipboard::writePicture(std::string_view bytes, std::string_view type)
{
    if (bytes.empty() || bytes.size() > x::desktop::ContentLimits{}.picture || !type.starts_with("image/")) return false;

    const std::string dib = dib_of(bytes);
    const HGLOBAL bitmap = dib.empty() ? nullptr : global_of(dib);
    const HGLOBAL png = type == "image/png" ? global_of(bytes) : nullptr; // keeps the transparency
    bool bitmapTaken = false;
    bool pngTaken = false;

    if (bitmap != nullptr || png != nullptr) {
        const OpenedClipboard opened;

        // The system owns the memory once taken
        if (opened.isOpen() && ::EmptyClipboard()) {
            bitmapTaken = bitmap != nullptr && ::SetClipboardData(CF_DIB, bitmap) != nullptr;
            pngTaken = png != nullptr && ::SetClipboardData(png_format(), png) != nullptr;
        }
    }
    if (bitmap != nullptr && !bitmapTaken) (void)::GlobalFree(bitmap);
    if (png != nullptr && !pngTaken) (void)::GlobalFree(png);
    return bitmapTaken || pngTaken;
}

void WinClipboard::watch(std::function<void(const std::string&)> changed)
{
    this->_watch.start([this, sequence = DWORD{0}](void) mutable -> std::optional<std::string> {
        const DWORD now = ::GetClipboardSequenceNumber();
        if (now == sequence) return std::nullopt;
        sequence = now;
        x::desktop::Clip clip = this->read(X_CLIPBOARD_TEXT, this->_limit);
        if (clip.status != x::desktop::ClipStatus::Ok) return std::nullopt;
        return std::move(clip.data);
    }, std::move(changed), WATCH_PERIOD, this->_limit);
}

std::unique_ptr<x::desktop::IClipboard> x::desktop::create_clipboard(const x::desktop::ClipboardOptions& options, std::string& error)
{
    error.clear();
    if (options.session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    return std::make_unique<WinClipboard>(options.limit);
}
