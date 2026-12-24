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
##  The controls of a window through UI Automation
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/accessibility/IAccessibility.hpp"
#include "x/desktop/platform/windows/worker.hpp"
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/accessibility/filter.hpp"
#include "x/desktop/hidden/mark.hpp"
#include <windows.h>
#include <uiautomation.h>
#include <unordered_map>
#include <objbase.h>
#include <oleauto.h>
#include <charconv>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define READ_WAIT std::chrono::seconds(10) // of a whole read
#define MAX_NODES 20000 // walked in a read
#define MAX_REFS 20000 // controls kept for press()
#define MAX_TEXT 4096 // characters of a value

//----------------------------------------------------------------//
/* STRUCT */

// A read in progress
struct Walk {
    const x::desktop::ReadOptions* options = nullptr;
    IUIAutomationTreeWalker* walker = nullptr;
    std::vector<x::desktop::Element> found;
    std::chrono::steady_clock::time_point deadline;
    std::size_t nodes = 0;
};

//----------------------------------------------------------------//
/* CLASS */

// Every COM object lives on the worker: the thread of the caller keeps its own apartment
class UiaAccessibility final: public x::desktop::IAccessibility {
    private:
        x::desktop::Com<IUIAutomation> _automation;
        std::unordered_map<std::string, x::desktop::Com<IUIAutomationElement>> _refs;
        mutable std::mutex _lock;
        std::string _error;
        x::desktop::Worker _worker; // last: ends before what it uses

        // ---------- Pre-Function -------- //
        void walk_(IUIAutomationElement& node, const int depth, Walk& walk);
        _nodiscard std::string keep_(IUIAutomationElement& node);
        _nodiscard IUIAutomationElement* element_(std::string_view ref);
        _nodiscard std::vector<x::desktop::Element> read_(const std::uint64_t window, const x::desktop::ReadOptions& options);
        _nodiscard bool press_(IUIAutomationElement& element);
        _nodiscard bool setValue_(IUIAutomationElement& element, std::string_view text);
        _nodiscard bool act_(std::string_view ref, const std::function<bool(IUIAutomationElement&)>& action);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Element> read(const std::uint64_t window, const x::desktop::ReadOptions& options) override;
        bool press(std::string_view ref) override;
        bool setValue(std::string_view ref, std::string_view text) override;
        bool focus(std::string_view ref) override;
        _nodiscard bool start(void);

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "uia";};
        _nodiscard std::string error(void) const override
        {
            const std::scoped_lock guard(this->_lock);
            return this->_error;
        };

        // ---------- Constructor --------- //
        UiaAccessibility():
            _worker{
                [](void) {
                    (void)::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
                    // Frames in the pixels of the screen, whatever the manifest of the application says
                    // xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
                    using Aware = HANDLE (WINAPI*)(HANDLE);
                    const Aware aware = reinterpret_cast<Aware>(reinterpret_cast<void*>(
                        ::GetProcAddress(::GetModuleHandleW(L"user32.dll"), "SetThreadDpiAwarenessContext")));
                    if (aware != nullptr) (void)aware(reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-4))); // per monitor v2
                }
            } {};

        // ----------- Destructor --------- //
        ~UiaAccessibility() override
        {
            this->_worker.run([this](void) {
                this->_refs.clear();
                this->_automation.reset();
                ::CoUninitialize();
            });
        };
};

//----------------------------------------------------------------//
/* TOOLS */

_nodiscard static std::string taken(BSTR text)
{
    if (text == nullptr) return "";

    const std::size_t length = std::min<std::size_t>(::SysStringLen(text), MAX_TEXT);
    std::string result = x::desktop::from_wide(std::wstring_view(text, length));
    ::SysFreeString(text);
    return result;
}

template <typename Pattern>
_nodiscard static x::desktop::Com<Pattern> pattern_of(IUIAutomationElement& element, const PATTERNID id)
{
    Pattern* pattern = nullptr;

    if (FAILED(element.GetCurrentPatternAs(id, __uuidof(Pattern), reinterpret_cast<void**>(&pattern)))) return nullptr;
    return x::desktop::Com<Pattern>(pattern);
}

_nodiscard static std::string role_of(const CONTROLTYPEID type)
{
    switch (type) {
        case UIA_ButtonControlTypeId:
        case UIA_SplitButtonControlTypeId:  return "button";
        case UIA_CheckBoxControlTypeId:     return "checkbox";
        case UIA_ComboBoxControlTypeId:     return "combobox";
        case UIA_EditControlTypeId:         return "textbox";
        case UIA_HyperlinkControlTypeId:    return "link";
        case UIA_ImageControlTypeId:        return "image";
        case UIA_ListItemControlTypeId:     return "listitem";
        case UIA_ListControlTypeId:         return "list";
        case UIA_MenuControlTypeId:
        case UIA_MenuBarControlTypeId:      return "menu";
        case UIA_MenuItemControlTypeId:     return "menuitem";
        case UIA_RadioButtonControlTypeId:  return "radio";
        case UIA_SliderControlTypeId:       return "slider";
        case UIA_SpinnerControlTypeId:      return "spinbutton";
        case UIA_StatusBarControlTypeId:    return "status";
        case UIA_TabItemControlTypeId:      return "tab";
        case UIA_TextControlTypeId:         return "text";
        case UIA_ToolBarControlTypeId:      return "toolbar";
        case UIA_TreeItemControlTypeId:     return "treeitem";
        case UIA_DataItemControlTypeId:     return "cell";
        case UIA_WindowControlTypeId:       return "window";
        case UIA_HeaderItemControlTypeId:   return "heading";
        case UIA_TableControlTypeId:
        case UIA_DataGridControlTypeId:     return "table";
        default:                            return "";
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

std::string UiaAccessibility::keep_(IUIAutomationElement& node)
{
    SAFEARRAY* array = nullptr;
    std::string ref;

    if (FAILED(node.GetRuntimeId(&array)) || array == nullptr) return ref;

    LONG first = 0;
    LONG last = -1;
    (void)::SafeArrayGetLBound(array, 1, &first);
    (void)::SafeArrayGetUBound(array, 1, &last);
    for (LONG index = first; index <= last; index++) {
        int part = 0;
        if (FAILED(::SafeArrayGetElement(array, &index, &part))) break;
        ref += (ref.empty() ? "uia:" : ".") + std::to_string(part);
    }
    (void)::SafeArrayDestroy(array);
    if (!ref.empty()) {
        (void)node.AddRef();
        this->_refs.insert_or_assign(ref, x::desktop::Com<IUIAutomationElement>(&node));
    }
    return ref;
}

void UiaAccessibility::walk_(IUIAutomationElement& node, const int depth, Walk& walk)
{
    if (walk.found.size() >= walk.options->limit || walk.nodes >= MAX_NODES || std::chrono::steady_clock::now() > walk.deadline) return;
    walk.nodes++;

    CONTROLTYPEID type = 0;
    BSTR name = nullptr;
    BOOL password = TRUE; // not answered: not known, so not read
    BOOL enabled = TRUE;
    BOOL focused = FALSE;
    x::desktop::Element element;

    (void)node.get_CurrentControlType(&type);
    (void)node.get_CurrentName(&name);
    if (FAILED(node.get_CurrentIsPassword(&password))) password = TRUE;
    (void)node.get_CurrentIsEnabled(&enabled);
    (void)node.get_CurrentHasKeyboardFocus(&focused);

    element.role = role_of(type);
    element.name = taken(name);
    element.enabled = enabled != FALSE;
    element.focused = focused != FALSE;
    element.depth = depth;
    element.secret = password != FALSE && (element.role == "textbox" || element.role.empty() || element.role == "combobox");

    // What tells that a field is secret is read before its value
    if (element.role == "textbox" || element.role == "combobox") {
        element.secret = element.secret || x::desktop::is_secret_name(element.name);
        if (!element.secret) {
            if (const x::desktop::Com<IUIAutomationValuePattern> pattern = pattern_of<IUIAutomationValuePattern>(node, UIA_ValuePatternId)) {
                BSTR value = nullptr;
                if (SUCCEEDED(pattern->get_CurrentValue(&value))) element.value = taken(value);
            }
        }
        if (x::desktop::is_masked_value(element.value)) {
            element.secret = true;
            element.value.clear();
        }
    } else if (element.role == "slider" || element.role == "spinbutton") {
        if (const x::desktop::Com<IUIAutomationRangeValuePattern> pattern = pattern_of<IUIAutomationRangeValuePattern>(node, UIA_RangeValuePatternId)) {
            double value = 0;
            if (SUCCEEDED(pattern->get_CurrentValue(&value))) {
                char text[32] = {};
                const std::to_chars_result result = std::to_chars(text, text + sizeof(text), value);
                element.value.assign(text, result.ptr);
            }
        }
    } else if (element.role == "checkbox") {
        if (const x::desktop::Com<IUIAutomationTogglePattern> pattern = pattern_of<IUIAutomationTogglePattern>(node, UIA_TogglePatternId)) {
            ToggleState state = ToggleState_Off;
            if (SUCCEEDED(pattern->get_CurrentToggleState(&state)) && state == ToggleState_On) element.value = "checked";
        }
    } else if (element.role == "radio") {
        if (const x::desktop::Com<IUIAutomationSelectionItemPattern> pattern = pattern_of<IUIAutomationSelectionItemPattern>(node, UIA_SelectionItemPatternId)) {
            BOOL selected = FALSE;
            if (SUCCEEDED(pattern->get_CurrentIsSelected(&selected)) && selected != FALSE) element.value = "checked";
        }
    }

    if ((!element.role.empty() || !element.name.empty()) && x::desktop::element_wanted(element, *walk.options)) {
        BOOL offscreen = FALSE;
        RECT frame = {};
        (void)node.get_CurrentIsOffscreen(&offscreen);
        if (offscreen == FALSE && SUCCEEDED(node.get_CurrentBoundingRectangle(&frame)) && frame.right > frame.left && frame.bottom > frame.top)
            element.frame = {static_cast<int>(frame.left), static_cast<int>(frame.top), static_cast<int>(frame.right - frame.left),
                static_cast<int>(frame.bottom - frame.top)};
        element.ref = this->keep_(node);
        walk.found.push_back(element);
    }

    // What is inside a secret field is its text
    if (element.secret || depth >= walk.options->depth) return;

    IUIAutomationElement* child = nullptr;
    if (FAILED(walk.walker->GetFirstChildElement(&node, &child))) return;

    x::desktop::Com<IUIAutomationElement> current(child);
    while (current && walk.found.size() < walk.options->limit) {
        this->walk_(*current, depth + 1, walk);
        if (walk.nodes >= MAX_NODES || std::chrono::steady_clock::now() > walk.deadline) return;
        IUIAutomationElement* next = nullptr;
        if (FAILED(walk.walker->GetNextSiblingElement(current.get(), &next))) return;
        current.reset(next);
    }
}

std::vector<x::desktop::Element> UiaAccessibility::read_(const std::uint64_t window, const x::desktop::ReadOptions& options)
{
    const HWND handle = window != 0 ? reinterpret_cast<HWND>(static_cast<std::uintptr_t>(window)) : ::GetForegroundWindow();

    if (handle == nullptr || ::IsWindow(handle) == FALSE) {
        this->_error = window != 0 ? "no window with this id" : "no active window";
        return {};
    }

    IUIAutomationElement* root = nullptr;
    IUIAutomationTreeWalker* walker = nullptr;
    const HRESULT found = this->_automation->ElementFromHandle(handle, &root);
    const x::desktop::Com<IUIAutomationElement> kept(root);
    const HRESULT walked = this->_automation->get_ControlViewWalker(&walker);
    const x::desktop::Com<IUIAutomationTreeWalker> walking(walker);
    if (FAILED(found) || FAILED(walked) || !kept || !walking) {
        this->_error = "the window gives no accessibility (it may run with more rights than this program)";
        return {};
    }

    if (this->_refs.size() > MAX_REFS) this->_refs.clear();

    Walk walk;
    walk.options = &options;
    walk.walker = walking.get();
    walk.deadline = std::chrono::steady_clock::now() + READ_WAIT;
    this->walk_(*kept, 0, walk);
    if (walk.found.empty()) this->_error = "nothing found in the window";
    return walk.found;
}

std::vector<x::desktop::Element> UiaAccessibility::read(const std::uint64_t window, const x::desktop::ReadOptions& options)
{
    const std::scoped_lock guard(this->_lock);
    std::vector<x::desktop::Element> found;

    this->_error.clear();
    this->_worker.run([&](void) {found = this->read_(window, options);});
    return found;
}

IUIAutomationElement* UiaAccessibility::element_(std::string_view ref)
{
    const auto found = this->_refs.find(std::string(ref));

    if (found == this->_refs.end()) {
        this->_error = "not a ref given by read()";
        return nullptr;
    }
    return found->second.get();
}

bool UiaAccessibility::act_(std::string_view ref, const std::function<bool(IUIAutomationElement&)>& action)
{
    const std::scoped_lock guard(this->_lock);
    bool done = false;

    this->_error.clear();
    this->_worker.run([&](void) {
        IUIAutomationElement* element = this->element_(ref);
        if (element != nullptr) done = action(*element);
    });
    return done;
}

bool UiaAccessibility::press_(IUIAutomationElement& element)
{
    if (const x::desktop::Com<IUIAutomationInvokePattern> invoke = pattern_of<IUIAutomationInvokePattern>(element, UIA_InvokePatternId))
        if (SUCCEEDED(invoke->Invoke())) return true;
    if (const x::desktop::Com<IUIAutomationTogglePattern> toggle = pattern_of<IUIAutomationTogglePattern>(element, UIA_TogglePatternId))
        if (SUCCEEDED(toggle->Toggle())) return true;
    if (const x::desktop::Com<IUIAutomationSelectionItemPattern> select = pattern_of<IUIAutomationSelectionItemPattern>(element, UIA_SelectionItemPatternId))
        if (SUCCEEDED(select->Select())) return true;
    if (const x::desktop::Com<IUIAutomationExpandCollapsePattern> expand = pattern_of<IUIAutomationExpandCollapsePattern>(element, UIA_ExpandCollapsePatternId))
        if (SUCCEEDED(expand->Expand())) return true;
    this->_error = "the control cannot be pressed (or refused)";
    return false;
}

bool UiaAccessibility::setValue_(IUIAutomationElement& element, std::string_view text)
{
    if (const x::desktop::Com<IUIAutomationValuePattern> pattern = pattern_of<IUIAutomationValuePattern>(element, UIA_ValuePatternId)) {
        const std::wstring wide = x::desktop::to_wide(text);
        const BSTR value = ::SysAllocStringLen(wide.data(), static_cast<UINT>(wide.size()));
        const HRESULT set = pattern->SetValue(value);
        ::SysFreeString(value);
        if (SUCCEEDED(set)) return true;
    }
    if (const x::desktop::Com<IUIAutomationRangeValuePattern> pattern = pattern_of<IUIAutomationRangeValuePattern>(element, UIA_RangeValuePatternId)) {
        double number = 0;
        const std::from_chars_result parsed = std::from_chars(text.data(), text.data() + text.size(), number);
        if (parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size() && SUCCEEDED(pattern->SetValue(number))) return true;
    }
    this->_error = "the control takes no value (or refused it)"; // never the text
    return false;
}

bool UiaAccessibility::press(std::string_view ref)
{
    return this->act_(ref, [this](IUIAutomationElement& element) {return this->press_(element);});
}

bool UiaAccessibility::setValue(std::string_view ref, std::string_view text)
{
    return this->act_(ref, [this, text](IUIAutomationElement& element) {return this->setValue_(element, text);});
}

bool UiaAccessibility::focus(std::string_view ref)
{
    return this->act_(ref, [this](IUIAutomationElement& element) {
        if (SUCCEEDED(element.SetFocus())) return true;
        this->_error = "the control refused the focus";
        return false;
    });
}

bool UiaAccessibility::start(void)
{
    bool started = false;

    this->_worker.run([&](void) {
        IUIAutomation* automation = nullptr;
        started = SUCCEEDED(::CoCreateInstance(__uuidof(CUIAutomation), nullptr, CLSCTX_INPROC_SERVER, __uuidof(IUIAutomation),
            reinterpret_cast<void**>(&automation)));
        this->_automation.reset(automation);
    });
    return started && this->_automation != nullptr;
}

std::unique_ptr<x::desktop::IAccessibility> x::desktop::create_accessibility(const x::desktop::Session& session, std::string& error,
    const x::desktop::ShellExtension& shell)
{
    (void)shell;
    error.clear();
    if (session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    if (x::desktop::is_hidden_session(session)) {
        error = "UI Automation does not reach a hidden desktop";
        return nullptr;
    }

    std::unique_ptr<UiaAccessibility> accessibility = std::make_unique<UiaAccessibility>();
    if (!accessibility->start()) {
        error = "UI Automation is not available";
        return nullptr;
    }
    return accessibility;
}
