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
##  @file XTestInjector.cpp

File Description:
##  Input of an X11 session through the XTest extension
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/input/backends.hpp"
#include "x/desktop/platform/linux/x11.hpp"
#include "x/desktop/input/plan.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <utility>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */

#define NOTCH 120
#define KEYCODE_OFFSET 8 // an X keycode is the evdev code + 8
#define EV_TAB 15
#define EV_ENTER 28
#define EV_LEFTSHIFT 42
#define EV_RIGHTALT 100
#define EV_LIMIT 248
#define SPARE_LIMIT 8 // keys lent at most to the characters the layout lacks
#define SPARE_WAIT std::chrono::milliseconds(10) // the other clients read the new mapping
#define REUSE_WAIT std::chrono::milliseconds(60) // and the keys typed with the one it replaces
#define FROZEN "frozen: input refused" // error() while frozen

//----------------------------------------------------------------//
/* STRUCT */

// libXtst, whose headers are often absent: declared here
struct XTestLibrary {
    utils::encapsulation::SharedObject object{"libXtst.so.6"};

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

    int (*query)(Display*, int*, int*, int*, int*) = load<int (*)(Display*, int*, int*, int*, int*)>("XTestQueryExtension");
    int (*grabControl)(Display*, int) = load<int (*)(Display*, int)>("XTestGrabControl");
    int (*motion)(Display*, int, int, int, unsigned long) = load<int (*)(Display*, int, int, int, unsigned long)>("XTestFakeMotionEvent");
    int (*button)(Display*, unsigned int, int, unsigned long) = load<int (*)(Display*, unsigned int, int, unsigned long)>("XTestFakeButtonEvent");
    int (*key)(Display*, unsigned int, int, unsigned long) = load<int (*)(Display*, unsigned int, int, unsigned long)>("XTestFakeKeyEvent");
};

//----------------------------------------------------------------//
/* STRUCT */

// A keycode without any symbol, lent to one character
struct SpareKey {
    KeyCode keycode = 0;
    KeySym symbol = NoSymbol; // NoSymbol: not lent yet
};

//----------------------------------------------------------------//
/* CLASS */

class XTestInjector final: public x::desktop::IInjector {
    private:
        mutable std::mutex _lock; // Xlib without XInitThreads
        const std::unique_ptr<x::desktop::X11Display> _display;
        const XTestLibrary& _xtest; // kept loaded
        const x::desktop::Size _screen;
        const x::desktop::Layout _layout;
        std::set<unsigned int> _keys; // keycodes held
        std::set<unsigned int> _buttons;
        std::vector<SpareKey> _spares; // found at the first character without a key
        std::size_t _lent = 0; // the next one to lend, then to lend again
        bool _searched = false;
        int _wheelX = 0; // part of a notch not told yet
        int _wheelY = 0;
        std::atomic<bool> _frozen{false};
        std::atomic<std::size_t> _dropped{0}; // of the last text(), the characters with no way to be typed

        // ---------- Pre-Function -------- //
        void key_(const unsigned int keycode, const bool down); // with the lock held
        void click_(const unsigned int button, int& pending);
        _nodiscard bool type_(const char32_t character); // false: no key of the server gives it, none to lend
        _nodiscard KeyCode spare_(const KeySym symbol); // 0: no free keycode
        void map_(const KeyCode keycode, const KeySym symbol);
        void findSpares_(void);
        void returnSpares_(void);

    public:
        // ---------- Pre-Function -------- //
        void mouseMove(const int x, const int y) override;
        void mouseButton(const x::desktop::MouseButton button, const bool down) override;
        void mouseWheel(const int dx, const int dy) override;
        void key(std::string_view code, const bool down) override;
        void text(std::string_view text) override;
        void releaseAll(void) override;
        bool freeze(const bool frozen) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override                                                             {return "xtest";};
        _nodiscard std::string error(void) const override;
        _nodiscard std::string characterOf(std::string_view code, const bool shift, const bool altgr) const override {return this->_layout.textOf(code, shift, altgr);};
        _nodiscard std::string codeOf(std::string_view character) const override                                     {return std::string(this->_layout.codeOf(character));};
        _nodiscard x::desktop::LockKeys lockKeys(void) const override                                                {return x::desktop::read_lock_keys();};

        // ---------- Constructor --------- //
        XTestInjector(std::unique_ptr<x::desktop::X11Display> display, const XTestLibrary& xtest, const x::desktop::Size screen, x::desktop::Layout layout)
        : _display{std::move(display)}, _xtest{xtest}, _screen{screen}, _layout{std::move(layout)} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~XTestInjector() override;
};

//----------------------------------------------------------------//
/* TOOLS */

_hot static unsigned int button_number(const x::desktop::MouseButton button)
{
    switch (button) {
        case x::desktop::MouseButton::Middle:  return 2;
        case x::desktop::MouseButton::Right:   return 3;
        case x::desktop::MouseButton::Back:    return 8;
        case x::desktop::MouseButton::Forward: return 9;
        default:                               return 1;
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

XTestInjector::~XTestInjector()
{
    this->releaseAll();
    this->returnSpares_();
}

void XTestInjector::key_(const unsigned int keycode, const bool down)
{
    if (down && this->_frozen.load()) return;
    (void)this->_xtest.key(this->_display->get(), keycode, down ? True : False, CurrentTime);
    if (down) this->_keys.insert(keycode);
    else this->_keys.erase(keycode);
}

// Wheel buttons: one click per notch
void XTestInjector::click_(const unsigned int button, int& pending)
{
    for (; pending >= NOTCH; pending -= NOTCH) {
        (void)this->_xtest.button(this->_display->get(), button, True, CurrentTime);
        (void)this->_xtest.button(this->_display->get(), button, False, CurrentTime);
    }
}

// Both levels, else the server makes the lower and upper cases of a single letter
void XTestInjector::map_(const KeyCode keycode, const KeySym symbol)
{
    const x::desktop::X11Library& x = this->_display->x();
    KeySym symbols[2] = {symbol, symbol};

    (void)x.changeKeyboardMapping(this->_display->get(), keycode, 2, symbols, 1);
    (void)x.sync(this->_display->get(), False);
}

void XTestInjector::findSpares_(void)
{
    const x::desktop::X11Library& x = this->_display->x();
    int first = 0;
    int last = 0;
    int width = 0;

    this->_searched = true;
    (void)x.displayKeycodes(this->_display->get(), &first, &last);
    KeySym* symbols = x.getKeyboardMapping(this->_display->get(), static_cast<KeyCode>(first), last - first + 1, &width);
    if (symbols == nullptr) return;
    // From the end: the first keycodes are the ones of the real keys
    for (int keycode = last; keycode >= first && this->_spares.size() < SPARE_LIMIT; --keycode) {
        const KeySym* row = symbols + static_cast<std::ptrdiff_t>(keycode - first) * width;
        if (std::all_of(row, row + width, [](const KeySym symbol) {return symbol == NoSymbol;}))
            this->_spares.push_back({static_cast<KeyCode>(keycode), NoSymbol});
    }
    (void)x.free(symbols);
}

KeyCode XTestInjector::spare_(const KeySym symbol)
{
    if (!this->_searched) this->findSpares_();
    for (const SpareKey& spare: this->_spares)
        if (spare.symbol == symbol) return spare.keycode;
    if (this->_spares.empty()) return 0;

    SpareKey& spare = this->_spares[this->_lent++ % this->_spares.size()];
    if (spare.symbol != NoSymbol) std::this_thread::sleep_for(REUSE_WAIT);
    spare.symbol = symbol;
    this->map_(spare.keycode, symbol);
    std::this_thread::sleep_for(SPARE_WAIT);
    return spare.keycode;
}

// The keys lent are empty again
void XTestInjector::returnSpares_(void)
{
    std::size_t lent = 0;

    for (const SpareKey& spare: this->_spares)
        if (spare.symbol != NoSymbol) ++lent;
    if (lent == 0) return;
    std::this_thread::sleep_for(REUSE_WAIT); // the last keys are read with their symbols
    for (SpareKey& spare: this->_spares) {
        if (spare.symbol == NoSymbol) continue;
        this->map_(spare.keycode, NoSymbol);
        spare.symbol = NoSymbol;
    }
}

// The mapping of the server is the truth on X11: shift and altgr are its levels
bool XTestInjector::type_(const char32_t character)
{
    const x::desktop::X11Library& x = this->_display->x();
    const KeySym symbol = character < 0x100 ? static_cast<KeySym>(character) : static_cast<KeySym>(0x01000000 | character);
    const KeyCode keycode = x.keysymToKeycode(this->_display->get(), symbol);

    if (character < 0x20 || (character >= 0x7F && character < 0xA0)) return false; // controls have no symbol
    // A key already lent is chosen by spare_, the mapping known here may be the one before
    const bool lent = std::any_of(this->_spares.begin(), this->_spares.end(), [keycode](const SpareKey& key) {return key.keycode == keycode;});
    for (unsigned int level = 0; keycode != 0 && !lent && level < 4; ++level) {
        if (x.keycodeToKeysym(this->_display->get(), keycode, 0, level) != symbol) continue;
        if ((level & 1) != 0) this->key_(EV_LEFTSHIFT + KEYCODE_OFFSET, true);
        if ((level & 2) != 0) this->key_(EV_RIGHTALT + KEYCODE_OFFSET, true);
        this->key_(keycode, true);
        this->key_(keycode, false);
        if ((level & 2) != 0) this->key_(EV_RIGHTALT + KEYCODE_OFFSET, false);
        if ((level & 1) != 0) this->key_(EV_LEFTSHIFT + KEYCODE_OFFSET, false);
        return true;
    }

    const KeyCode spare = this->spare_(symbol);
    if (spare == 0) return false;
    this->key_(spare, true);
    this->key_(spare, false);
    (void)x.flush(this->_display->get());
    return true;
}

void XTestInjector::mouseMove(const int x, const int y)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    Display* display = this->_display->get();
    const int screen = DefaultScreen(display);
    int rootX = x;
    int rootY = y;

    if (this->_frozen.load()) return;
    if (this->_screen.width > 0) rootX = static_cast<int>(static_cast<long long>(x) * DisplayWidth(display, screen) / this->_screen.width);
    if (this->_screen.height > 0) rootY = static_cast<int>(static_cast<long long>(y) * DisplayHeight(display, screen) / this->_screen.height);
    (void)this->_xtest.motion(display, screen, rootX, rootY, CurrentTime);
    (void)this->_display->x().flush(display);
}

void XTestInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const unsigned int number = button_number(button);

    if (this->_frozen.load()) return;
    (void)this->_xtest.button(this->_display->get(), number, down ? True : False, CurrentTime);
    if (down) this->_buttons.insert(number);
    else this->_buttons.erase(number);
    (void)this->_display->x().flush(this->_display->get());
}

void XTestInjector::mouseWheel(const int dx, const int dy)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    int up = 0;
    int down = 0;
    int left = 0;
    int right = 0;

    if (this->_frozen.load()) return;
    this->_wheelX += dx;
    this->_wheelY += dy;
    if (this->_wheelY > 0) up = std::exchange(this->_wheelY, this->_wheelY % NOTCH);
    else down = -std::exchange(this->_wheelY, this->_wheelY % NOTCH);
    if (this->_wheelX > 0) left = std::exchange(this->_wheelX, this->_wheelX % NOTCH);
    else right = -std::exchange(this->_wheelX, this->_wheelX % NOTCH);
    this->click_(4, up);
    this->click_(5, down);
    this->click_(6, left);
    this->click_(7, right);
    (void)this->_display->x().flush(this->_display->get());
}

void XTestInjector::key(std::string_view code, const bool down)
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);
    std::lock_guard<std::mutex> lock(this->_lock);

    if (!info || info->evdev <= 0 || info->evdev >= EV_LIMIT) return;
    this->key_(static_cast<unsigned int>(info->evdev + KEYCODE_OFFSET), down);
    (void)this->_display->x().flush(this->_display->get());
}

void XTestInjector::text(std::string_view text)
{
    const std::u32string characters = x::app::to_utf32(text);
    std::lock_guard<std::mutex> lock(this->_lock);

    this->_dropped.store(0);
    for (std::size_t i = 0; i < characters.size(); ++i) {
        const char32_t character = characters[i];
        if (this->_frozen.load()) break;
        if (character == U'\r' && i + 1 < characters.size() && characters[i + 1] == U'\n') continue;

        if (character == U'\n' || character == U'\r') {
            this->key_(EV_ENTER + KEYCODE_OFFSET, true);
            this->key_(EV_ENTER + KEYCODE_OFFSET, false);
        } else if (character == U'\t') {
            this->key_(EV_TAB + KEYCODE_OFFSET, true);
            this->key_(EV_TAB + KEYCODE_OFFSET, false);
        } else if (!this->type_(character)) {
            // Dead keys, or the unicode input of gtk
            std::size_t dropped = 0;

            const std::vector<x::desktop::KeyTap> taps = x::desktop::plan_text(this->_layout, x::app::to_utf8(std::u32string(1, character)), &dropped);
            this->_dropped.fetch_add(dropped);
            for (const x::desktop::KeyTap& tap: taps)
                for (const x::desktop::KeyStep& step: tap)
                    this->key_(static_cast<unsigned int>(step.evdev + KEYCODE_OFFSET), step.down);
        }
    }
    (void)this->_display->x().flush(this->_display->get());
}

void XTestInjector::releaseAll(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const std::set<unsigned int> keys = this->_keys;

    for (const unsigned int keycode: keys)
        this->key_(keycode, false);
    for (const unsigned int button: this->_buttons)
        (void)this->_xtest.button(this->_display->get(), button, False, CurrentTime);
    this->_buttons.clear();
    (void)this->_display->x().flush(this->_display->get());
}

bool XTestInjector::freeze(const bool frozen)
{
    this->_frozen.store(frozen); // first: a text being written stops on its own
    if (frozen) this->releaseAll(); // waits for the write under way
    return true;
}

std::string XTestInjector::error(void) const
{
    const std::size_t dropped = this->_dropped.load();

    if (this->_frozen.load()) return FROZEN;
    if (dropped != 0) return std::to_string(dropped) + " character(s) of the text cannot be typed with this keyboard layout";
    return "";
}

std::unique_ptr<x::desktop::IInjector> x::desktop::create_xtest_injector(const x::desktop::InjectorOptions& options, std::string& error)
{
    std::unique_ptr<x::desktop::X11Display> display = std::make_unique<x::desktop::X11Display>(error);
    const XTestLibrary* xtest = nullptr;
    int ignored = 0;

    if (!display->isOpen()) return nullptr;
    try {
        xtest = &x::desktop::kept_library<XTestLibrary>();
    } catch (const utils::exception::IException& e) {
        error = "libXtst is not installed";
        return nullptr;
    }
    if (xtest->query(display->get(), &ignored, &ignored, &ignored, &ignored) == 0) {
        error = "XTest extension missing";
        return nullptr;
    }
    (void)xtest->grabControl(display->get(), True); // still working while another client grabs the server
    return std::make_unique<XTestInjector>(std::move(display), *xtest, options.screen, x::desktop::load_session_layout(options.session));
}
