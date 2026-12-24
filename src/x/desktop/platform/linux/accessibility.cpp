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
##  @file accessibility.cpp

File Description:
##  The controls of a window through AT-SPI, on its own D-Bus
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/accessibility/IAccessibility.hpp"
#include "x/desktop/accessibility/filter.hpp"
#include "x/desktop/platform/linux/dbus.hpp"
#include "x/desktop/hidden/mark.hpp"
#include <charconv>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define REGISTRY "org.a11y.atspi.Registry"
#define ROOT_PATH "/org/a11y/atspi/accessible/root"
#define NULL_PATH "/org/a11y/atspi/null"
#define ACCESSIBLE "org.a11y.atspi.Accessible"
#define COMPONENT "org.a11y.atspi.Component"
#define PROPERTIES "org.freedesktop.DBus.Properties"

/* AtspiStateType, bits of GetState */
#define STATE_ACTIVE 1
#define STATE_CHECKED 4
#define STATE_DEFUNCT 6
#define STATE_EDITABLE 7
#define STATE_ENABLED 8
#define STATE_FOCUSED 12
#define STATE_PRESSED 20
#define STATE_SENSITIVE 24
#define STATE_SHOWING 25

#define ROLE_PASSWORD_TEXT 40 // AtspiRole

#define SCREEN_COORDINATES 0
#define WINDOW_COORDINATES 1

#define CALL_WAIT std::chrono::milliseconds(1000) // an application that does not answer
#define READ_WAIT std::chrono::seconds(10) // of a whole read
#define MAX_NODES 20000 // walked in a read
#define MAX_TEXT 4096 // bytes of a value

//----------------------------------------------------------------//
/* STRUCT */

struct Node {
    std::string bus;
    std::string path;
};

// A read in progress
struct Walk {
    const x::desktop::ReadOptions* options = nullptr;
    std::vector<x::desktop::Element> found;
    std::chrono::steady_clock::time_point deadline;
    std::size_t nodes = 0;
    int coordinates = SCREEN_COORDINATES;
    bool placed = true; // false: where the window is, is not known
    int dx = 0; // added to the extents
    int dy = 0;
};

//----------------------------------------------------------------//
/* CLASS */

class AtSpiAccessibility final: public x::desktop::IAccessibility {
    private:
        std::unique_ptr<x::desktop::SessionBus> _bus; // the bus of the accessibility
        x::desktop::WindowsOptions _options;
        std::unique_ptr<x::desktop::IWindows> _windows; // nullptr: no window list
        mutable std::mutex _lock;
        std::string _error;

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::vector<x::desktop::BusValue>> call_(const Node& node, const std::string& interface, const std::string& member, const std::vector<x::desktop::BusArgument>& arguments = {});
        _nodiscard std::optional<x::desktop::BusValue> property_(const Node& node, const std::string& interface, const std::string& name);
        _nodiscard std::string name_(const Node& node);
        _nodiscard std::vector<Node> children_(const Node& node);
        _nodiscard std::uint64_t states_(const Node& node);
        _nodiscard x::desktop::Rect extents_(const Node& node, const int coordinates);
        _nodiscard long long pid_(const std::string& bus);
        _nodiscard std::string text_(const Node& node);
        _nodiscard std::optional<Node> window_(const std::optional<x::desktop::WindowInfo>& info);
        void walk_(const Node& node, const int depth, Walk& walk);
        _nodiscard std::optional<Node> node_(std::string_view ref);
        _nodiscard bool act_(std::string_view ref, const std::string& interface, const std::string& member, const std::vector<x::desktop::BusArgument>& arguments);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Element> read(const std::uint64_t window, const x::desktop::ReadOptions& options) override;
        bool press(std::string_view ref) override;
        bool setValue(std::string_view ref, std::string_view text) override;
        bool focus(std::string_view ref) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "at-spi";};
        _nodiscard std::string error(void) const override
        {
            const std::scoped_lock guard(this->_lock);
            return this->_error;
        };

        // ---------- Constructor --------- //
        AtSpiAccessibility(std::unique_ptr<x::desktop::SessionBus> bus, const x::desktop::WindowsOptions& options):
            _bus{std::move(bus)}, _options{options}
        {
            std::string error;
            this->_windows = x::desktop::create_windows(options, error);
        };
};

//----------------------------------------------------------------//
/* TOOLS */

_nodiscard static bool has(const std::uint64_t states, const int state)
{
    return ((states >> state) & 1) != 0;
}

// The roles of AtspiRole this library names, "": a container or an unknown one
_nodiscard static std::string role_of(const long long role, const std::uint64_t states)
{
    switch (role) {
        case 2:   return "alert";
        case 7:   return "checkbox";
        case 8:   return "menuitem"; // checkable
        case 11:  return "combobox";
        case 16:  return "dialog";
        case 23:
        case 69:  return "window";
        case 27:  return "image";
        case 29:  return "text"; // label
        case 31:  return "list";
        case 32:  return "listitem";
        case 33:
        case 41:  return "menu";
        case 35:
        case 45:  return "menuitem";
        case 37:  return "tab";
        case 40:  return "textbox"; // password
        case 43:
        case 129: return "button";
        case 44:  return "radio";
        case 51:  return "slider";
        case 52:  return "spinbutton";
        case 54:  return "status";
        case 55:  return "table";
        case 56:  return "cell";
        case 61:  return has(states, STATE_EDITABLE) ? "textbox" : "text";
        case 62:  return "toggle";
        case 63:  return "toolbar";
        case 73:
        case 81:
        case 116: return "text";
        case 76:
        case 79:  return "textbox";
        case 83:  return "heading";
        case 88:  return "link";
        case 91:  return "treeitem";
        case 130: return "switch";
        default:  return has(states, STATE_EDITABLE) ? "textbox" : "";
    }
}

// Cut at a character of UTF-8, the marks of the embedded objects (U+FFFC) taken out
_nodiscard static std::string cleaned(std::string text)
{
    for (std::size_t at = text.find("\xEF\xBF\xBC"); at != std::string::npos; at = text.find("\xEF\xBF\xBC", at))
        text.erase(at, 3);
    if (text.size() <= MAX_TEXT) return text;

    std::size_t end = MAX_TEXT;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80)
        end--;
    text.resize(end);
    return text;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<std::vector<x::desktop::BusValue>> AtSpiAccessibility::call_(const Node& node, const std::string& interface, const std::string& member,
    const std::vector<x::desktop::BusArgument>& arguments)
{
    return this->_bus->call({node.bus, node.path, interface, member}, arguments, this->_error, CALL_WAIT);
}

std::optional<x::desktop::BusValue> AtSpiAccessibility::property_(const Node& node, const std::string& interface, const std::string& name)
{
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->call_(node, PROPERTIES, "Get", {interface, name});

    if (!answer || answer->empty() || answer->front().items.empty()) return std::nullopt;
    return answer->front().items.front();
}

std::string AtSpiAccessibility::name_(const Node& node)
{
    const std::optional<x::desktop::BusValue> name = this->property_(node, ACCESSIBLE, "Name");

    return name ? cleaned(name->text) : "";
}

std::vector<Node> AtSpiAccessibility::children_(const Node& node)
{
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->call_(node, ACCESSIBLE, "GetChildren");
    std::vector<Node> children;

    if (!answer || answer->empty()) return children;
    for (const x::desktop::BusValue& child: answer->front().items)
        if (child.items.size() == 2 && child.items[1].text != NULL_PATH) children.push_back({child.items[0].text, child.items[1].text});
    return children;
}

std::uint64_t AtSpiAccessibility::states_(const Node& node)
{
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->call_(node, ACCESSIBLE, "GetState");

    if (!answer || answer->empty() || answer->front().items.size() < 2) return 0;
    return static_cast<std::uint64_t>(answer->front().items[0].number) | (static_cast<std::uint64_t>(answer->front().items[1].number) << 32);
}

x::desktop::Rect AtSpiAccessibility::extents_(const Node& node, const int coordinates)
{
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->call_(node, COMPONENT, "GetExtents", {static_cast<std::uint32_t>(coordinates)});

    if (!answer || answer->empty() || answer->front().items.size() < 4) return {};

    const std::vector<x::desktop::BusValue>& items = answer->front().items;
    const x::desktop::Rect frame = {static_cast<int>(items[0].number), static_cast<int>(items[1].number),
        static_cast<int>(items[2].number), static_cast<int>(items[3].number)};
    if (frame.width <= 0 || frame.height <= 0) return {};
    return frame;
}

long long AtSpiAccessibility::pid_(const std::string& bus)
{
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->_bus->call(
        {"org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "GetConnectionUnixProcessID"}, {bus}, this->_error, CALL_WAIT);

    return answer && !answer->empty() ? answer->front().number : 0;
}

std::string AtSpiAccessibility::text_(const Node& node)
{
    const std::optional<std::vector<x::desktop::BusValue>> answer = this->call_(node, "org.a11y.atspi.Text", "GetText", {std::int32_t{0}, std::int32_t{-1}});

    return answer && !answer->empty() ? cleaned(answer->front().text) : "";
}

// The accessible of a window: by the process and the title of the window list, else the active one
std::optional<Node> AtSpiAccessibility::window_(const std::optional<x::desktop::WindowInfo>& info)
{
    std::vector<Node> titled; // of any process: a sandbox hides the real one

    for (const Node& application: this->children_({REGISTRY, ROOT_PATH})) {
        const std::vector<Node> windows = this->children_(application);
        const bool owner = info && this->pid_(application.bus) == info->pid;
        for (const Node& window: windows) {
            if (!info) {
                if (has(this->states_(window), STATE_ACTIVE)) return window;
                continue;
            }
            const bool same = this->name_(window) == info->title;
            if (owner && (same || windows.size() == 1)) return window;
            if (owner && has(this->states_(window), STATE_ACTIVE)) titled.insert(titled.begin(), window);
            if (!owner && same) titled.push_back(window);
        }
    }
    if (!titled.empty()) return titled.front();
    return std::nullopt;
}

void AtSpiAccessibility::walk_(const Node& node, const int depth, Walk& walk)
{
    if (walk.found.size() >= walk.options->limit || walk.nodes >= MAX_NODES || std::chrono::steady_clock::now() > walk.deadline) return;
    walk.nodes++;

    const std::optional<std::vector<x::desktop::BusValue>> answered = this->call_(node, ACCESSIBLE, "GetRole");
    if (!answered || answered->empty()) return;

    const long long number = answered->front().number;
    const std::uint64_t states = this->states_(node);
    if (has(states, STATE_DEFUNCT)) return;

    x::desktop::Element element;
    element.ref = node.bus + "|" + node.path;
    element.role = role_of(number, states);
    element.name = this->name_(node);
    element.focused = has(states, STATE_FOCUSED);
    element.enabled = has(states, STATE_ENABLED) || has(states, STATE_SENSITIVE);
    element.depth = depth;
    element.secret = number == ROLE_PASSWORD_TEXT;

    // What tells that a field is secret is read before its value
    if (element.role == "textbox") {
        if (!element.secret) {
            const std::optional<std::vector<x::desktop::BusValue>> attributes = this->call_(node, ACCESSIBLE, "GetAttributes");
            // Not answered: not known, so not read
            element.secret = !attributes || attributes->empty() || x::desktop::is_secret_name(element.name);
            if (attributes && !attributes->empty())
                for (const x::desktop::BusValue& attribute: attributes->front().items)
                    if (attribute.items.size() == 2 && attribute.items[0].text == "text-input-type" && attribute.items[1].text == "password")
                        element.secret = true;
        }
        if (!element.secret) element.value = this->text_(node);
        if (x::desktop::is_masked_value(element.value)) {
            element.secret = true;
            element.value.clear();
        }
    } else if (element.role == "slider" || element.role == "spinbutton") {
        if (const std::optional<x::desktop::BusValue> current = this->property_(node, "org.a11y.atspi.Value", "CurrentValue")) {
            char text[32] = {};
            const std::to_chars_result result = std::to_chars(text, text + sizeof(text), current->real);
            element.value.assign(text, result.ptr);
        }
    } else if (element.role == "checkbox" || element.role == "radio" || element.role == "switch" || element.role == "toggle") {
        element.value = has(states, STATE_CHECKED) || has(states, STATE_PRESSED) ? "checked" : "";
    } else if (element.name.empty() && (element.role == "text" || element.role == "heading")) {
        element.name = this->text_(node);
    }

    if ((!element.role.empty() || !element.name.empty()) && x::desktop::element_wanted(element, *walk.options)) {
        if (walk.placed && has(states, STATE_SHOWING)) {
            element.frame = this->extents_(node, walk.coordinates);
            if (element.frame.width > 0) {
                element.frame.x += walk.dx;
                element.frame.y += walk.dy;
            }
        }
        walk.found.push_back(element);
    }

    // What is inside a secret field is its text
    if (element.secret || depth >= walk.options->depth) return;
    for (const Node& child: this->children_(node))
        this->walk_(child, depth + 1, walk);
}

std::vector<x::desktop::Element> AtSpiAccessibility::read(const std::uint64_t window, const x::desktop::ReadOptions& options)
{
    const std::scoped_lock guard(this->_lock);
    std::optional<x::desktop::WindowInfo> info;

    this->_error.clear();
    if (window != 0) {
        if (this->_windows) info = this->_windows->info(window);
        if (!info) {
            this->_error = this->_windows ? "no window with this id" : "no window list: only the window 0 can be read";
            return {};
        }
    } else if (this->_windows) {
        if (const std::optional<std::uint64_t> focused = this->_windows->focused()) info = this->_windows->info(*focused);
    }
    const std::optional<Node> root = this->window_(info);
    if (!root) {
        this->_error = "the window gives no accessibility (application without it, or not turned on)";
        return {};
    }

    Walk walk;
    walk.options = &options;
    walk.deadline = std::chrono::steady_clock::now() + READ_WAIT;
    if (this->_options.session.display != x::desktop::DisplayServer::X11) {
        // Wayland: an application knows its window only, the list says where it is
        walk.coordinates = WINDOW_COORDINATES;
        walk.placed = info && info->frame.width > 0;
        if (walk.placed) {
            const x::desktop::Rect origin = this->extents_(*root, WINDOW_COORDINATES);
            walk.dx = info->frame.x - origin.x;
            walk.dy = info->frame.y - origin.y;
        }
    }
    this->walk_(*root, 0, walk);
    // The errors of the optional calls (no text, no value) are not those of the read
    this->_error = walk.found.empty() ? "nothing found in the window" : "";
    return walk.found;
}

std::optional<Node> AtSpiAccessibility::node_(std::string_view ref)
{
    const std::size_t cut = ref.find('|');

    if (cut == std::string_view::npos || !ref.starts_with(':') || !ref.substr(cut + 1).starts_with("/org/a11y/atspi/")) {
        this->_error = "not a ref given by read()";
        return std::nullopt;
    }
    return Node{std::string(ref.substr(0, cut)), std::string(ref.substr(cut + 1))};
}

bool AtSpiAccessibility::act_(std::string_view ref, const std::string& interface, const std::string& member, const std::vector<x::desktop::BusArgument>& arguments)
{
    const std::optional<Node> node = this->node_(ref);

    if (!node) return false;

    const std::optional<std::vector<x::desktop::BusValue>> answer = this->call_(*node, interface, member, arguments);
    if (!answer) return false;
    if (answer->empty() || answer->front().number == 0) {
        this->_error = "the control refused " + member;
        return false;
    }
    return true;
}

bool AtSpiAccessibility::press(std::string_view ref)
{
    const std::scoped_lock guard(this->_lock);

    this->_error.clear();
    return this->act_(ref, "org.a11y.atspi.Action", "DoAction", {std::int32_t{0}});
}

bool AtSpiAccessibility::focus(std::string_view ref)
{
    const std::scoped_lock guard(this->_lock);

    this->_error.clear();
    return this->act_(ref, COMPONENT, "GrabFocus", {});
}

bool AtSpiAccessibility::setValue(std::string_view ref, std::string_view text)
{
    const std::scoped_lock guard(this->_lock);

    this->_error.clear();
    if (this->act_(ref, "org.a11y.atspi.EditableText", "SetTextContents", {std::string(text)})) return true;

    // A slider or a spin button: a number
    const std::optional<Node> node = this->node_(ref);
    double number = 0;
    const std::from_chars_result parsed = std::from_chars(text.data(), text.data() + text.size(), number);
    if (!node || parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) return false;
    if (!this->call_(*node, PROPERTIES, "Set", {std::string("org.a11y.atspi.Value"), std::string("CurrentValue"), x::desktop::BusVariant{number}})) return false;
    this->_error.clear();
    return true;
}

std::unique_ptr<x::desktop::IAccessibility> x::desktop::create_accessibility(const x::desktop::Session& session, std::string& error,
    const x::desktop::ShellExtension& shell)
{
    error.clear();
    if (session.display != x::desktop::DisplayServer::X11 && session.display != x::desktop::DisplayServer::Wayland) {
        error = "no graphical session";
        return nullptr;
    }
    // Its programs are on a bus of their own: reading here would give a window of the real desktop
    if (x::desktop::is_hidden_session(session)) {
        error = "AT-SPI does not reach a hidden desktop";
        return nullptr;
    }

    const std::unique_ptr<x::desktop::SessionBus> bus = x::desktop::connect_session_bus(error);
    if (!bus) return nullptr;

    const std::optional<std::vector<x::desktop::BusValue>> address = bus->call({"org.a11y.Bus", "/org/a11y/bus", "org.a11y.Bus", "GetAddress"}, {}, error);
    if (!address || address->empty() || address->front().text.empty()) {
        error = "no accessibility bus (at-spi2-core): " + error;
        return nullptr;
    }

    std::unique_ptr<x::desktop::SessionBus> accessibility = x::desktop::connect_bus(address->front().text, error);
    if (!accessibility) return nullptr;
    return std::make_unique<AtSpiAccessibility>(std::move(accessibility), x::desktop::WindowsOptions{session, shell});
}
