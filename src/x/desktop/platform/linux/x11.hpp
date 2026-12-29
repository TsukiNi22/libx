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
##  @file x11.hpp

File Description:
##  libX11 loaded when needed: no link to it
\**************************************************************/

#ifndef X_DESKTOP_X11_H
    #define X_DESKTOP_X11_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Encapsulation
    #include <utils/utils.hpp>  // _cold, _nodiscard, utils::encapsulation::SharedObject
    #include <X11/XKBlib.h>     // XkbKeycodeToKeysym
    #include <X11/Xutil.h>      // XClassHint
    #include <X11/Xatom.h>      // XA_STRING, XA_ATOM, XA_CARDINAL, XA_WINDOW
    #include <X11/Xlib.h>       // Display, Window, Atom, XEvent
    #include <string>           // std::string
    //----------------------------------------------------------------//
    /* DEFINE */
    #undef None // the macro of Xlib hides the names "None" of C++: write 0

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// The functions of libX11 used by the backends
struct X11Library {
    utils::encapsulation::SharedObject object{"libX11.so.6"};

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

    decltype(&::XOpenDisplay) openDisplay = load<decltype(&::XOpenDisplay)>("XOpenDisplay");
    decltype(&::XCloseDisplay) closeDisplay = load<decltype(&::XCloseDisplay)>("XCloseDisplay");
    decltype(&::XSetErrorHandler) setErrorHandler = load<decltype(&::XSetErrorHandler)>("XSetErrorHandler");
    decltype(&::XSetIOErrorExitHandler) setIOErrorExitHandler = load<decltype(&::XSetIOErrorExitHandler)>("XSetIOErrorExitHandler");
    decltype(&::XInternAtom) internAtom = load<decltype(&::XInternAtom)>("XInternAtom");
    decltype(&::XGetAtomName) getAtomName = load<decltype(&::XGetAtomName)>("XGetAtomName");
    decltype(&::XGetWindowProperty) getWindowProperty = load<decltype(&::XGetWindowProperty)>("XGetWindowProperty");
    decltype(&::XChangeProperty) changeProperty = load<decltype(&::XChangeProperty)>("XChangeProperty");
    decltype(&::XDeleteProperty) deleteProperty = load<decltype(&::XDeleteProperty)>("XDeleteProperty");
    decltype(&::XGetClassHint) getClassHint = load<decltype(&::XGetClassHint)>("XGetClassHint");
    decltype(&::XGetWindowAttributes) getWindowAttributes = load<decltype(&::XGetWindowAttributes)>("XGetWindowAttributes");
    decltype(&::XTranslateCoordinates) translateCoordinates = load<decltype(&::XTranslateCoordinates)>("XTranslateCoordinates");
    decltype(&::XCreateSimpleWindow) createSimpleWindow = load<decltype(&::XCreateSimpleWindow)>("XCreateSimpleWindow");
    decltype(&::XDestroyWindow) destroyWindow = load<decltype(&::XDestroyWindow)>("XDestroyWindow");
    decltype(&::XSelectInput) selectInput = load<decltype(&::XSelectInput)>("XSelectInput");
    decltype(&::XMapRaised) mapRaised = load<decltype(&::XMapRaised)>("XMapRaised");
    decltype(&::XSendEvent) sendEvent = load<decltype(&::XSendEvent)>("XSendEvent");
    decltype(&::XNextEvent) nextEvent = load<decltype(&::XNextEvent)>("XNextEvent");
    decltype(&::XPending) pending = load<decltype(&::XPending)>("XPending");
    decltype(&::XConvertSelection) convertSelection = load<decltype(&::XConvertSelection)>("XConvertSelection");
    decltype(&::XSetSelectionOwner) setSelectionOwner = load<decltype(&::XSetSelectionOwner)>("XSetSelectionOwner");
    decltype(&::XGetSelectionOwner) getSelectionOwner = load<decltype(&::XGetSelectionOwner)>("XGetSelectionOwner");
    decltype(&::XKeysymToKeycode) keysymToKeycode = load<decltype(&::XKeysymToKeycode)>("XKeysymToKeycode");
    decltype(&::XDisplayKeycodes) displayKeycodes = load<decltype(&::XDisplayKeycodes)>("XDisplayKeycodes");
    decltype(&::XGetKeyboardMapping) getKeyboardMapping = load<decltype(&::XGetKeyboardMapping)>("XGetKeyboardMapping");
    decltype(&::XChangeKeyboardMapping) changeKeyboardMapping = load<decltype(&::XChangeKeyboardMapping)>("XChangeKeyboardMapping");
    decltype(&::XkbKeycodeToKeysym) keycodeToKeysym = load<decltype(&::XkbKeycodeToKeysym)>("XkbKeycodeToKeysym");
    decltype(&::XFlush) flush = load<decltype(&::XFlush)>("XFlush");
    decltype(&::XSync) sync = load<decltype(&::XSync)>("XSync");
    decltype(&::XFree) free = load<decltype(&::XFree)>("XFree");

    /* capture of the keys */
    decltype(&::XQueryExtension) queryExtension = load<decltype(&::XQueryExtension)>("XQueryExtension");
    decltype(&::XGetEventData) getEventData = load<decltype(&::XGetEventData)>("XGetEventData");
    decltype(&::XFreeEventData) freeEventData = load<decltype(&::XFreeEventData)>("XFreeEventData");
    decltype(&::XkbGetState) keyboardState = load<decltype(&::XkbGetState)>("XkbGetState");
    decltype(&::XkbLookupKeySym) lookupKeySym = load<decltype(&::XkbLookupKeySym)>("XkbLookupKeySym");
    decltype(&::XRefreshKeyboardMapping) refreshMapping = load<decltype(&::XRefreshKeyboardMapping)>("XRefreshKeyboardMapping");
};

//----------------------------------------------------------------//
/* TOOLS */

// A library extending libX11 is never unloaded: XCloseDisplay runs the close hooks it registered
template<typename Library>
_cold _nodiscard const Library& kept_library(void)
{
    static const Library* const loaded = new Library(); // never deleted; a throw lets the next call try again

    return *loaded;
}

//----------------------------------------------------------------//
/* CLASS */

// One connection to the X server, its errors (a window just closed) ignored instead of ending the process
class X11Display {
    private:
        const x::desktop::X11Library* _x = nullptr;
        Display* _display = nullptr;
        bool _broken = false; // the server is gone

    public:
        // ------------ Function ---------- //
        _nodiscard inline bool isOpen(void) const                     {return this->_display != nullptr;};
        _nodiscard inline bool isBroken(void) const                   {return this->_broken;};
        _nodiscard inline Display* get(void) const                    {return this->_display;};
        _nodiscard inline const x::desktop::X11Library& x(void) const {return *this->_x;}; // only when isOpen()
        _nodiscard inline Window root(void) const                     {return DefaultRootWindow(this->_display);};
        _nodiscard inline Atom atom(const char* name) const           {return this->_x->internAtom(this->_display, name, False);};

        // ------------ Operator ---------- //
        X11Display& operator=(const X11Display&) = delete;

        // ---------- Constructor --------- //
        explicit X11Display(std::string& error); // error: why it is not open
        X11Display(const X11Display&) = delete;

        // ----------- Destructor --------- //
        ~X11Display() noexcept;
};

} // namespace end

#endif /* X_DESKTOP_X11_H */
