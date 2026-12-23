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
##  @file dbus.cpp

File Description:
##  Definition of the SessionBus's methods
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/dbus.hpp"

//----------------------------------------------------------------//
/* DEFINE */

/* values of the protocol (dbus-protocol.h), part of its stable ABI */
#define BUS_SESSION 0
#define TYPE_INVALID 0
#define TYPE_ARRAY 'a'
#define TYPE_STRUCT 'r'
#define TYPE_VARIANT 'v'
#define TYPE_DICT_ENTRY 'e'
#define TYPE_STRING 's'
#define TYPE_OBJECT_PATH 'o'
#define TYPE_SIGNATURE 'g'
#define TYPE_BOOLEAN 'b'
#define TYPE_INT32 'i'
#define TYPE_UINT64 't'
#define CALL_TIMEOUT 3000 // milliseconds

//----------------------------------------------------------------//
/* STRUCT */

// The ABI of libdbus-1 used here, declared to build without its headers
struct BusError {
    const char* name;
    const char* message;
    unsigned int flags;
    void* padding;
};

struct BusIterator {
    _alignas(8) unsigned char opaque[128]; // larger than DBusMessageIter, filled by the library
};

union BusBasic {
    const char* text;
    std::uint64_t u64;
    std::int64_t i64;
    std::uint32_t u32;
    std::int32_t i32;
    std::uint16_t u16;
    std::int16_t i16;
    unsigned char byte;
    double real;
};

struct BusLibrary {
    utils::encapsulation::SharedObject object{"libdbus-1.so.3"};
    int (*threadsInit)(void) = load<int (*)(void)>("dbus_threads_init_default");
    void (*errorInit)(BusError*) = load<void (*)(BusError*)>("dbus_error_init");
    void (*errorFree)(BusError*) = load<void (*)(BusError*)>("dbus_error_free");
    void* (*busGet)(int, BusError*) = load<void* (*)(int, BusError*)>("dbus_bus_get_private");
    const char* (*uniqueName)(void*) = load<const char* (*)(void*)>("dbus_bus_get_unique_name");
    void (*exitOnDisconnect)(void*, unsigned int) = load<void (*)(void*, unsigned int)>("dbus_connection_set_exit_on_disconnect");
    void (*close)(void*) = load<void (*)(void*)>("dbus_connection_close");
    void (*unrefConnection)(void*) = load<void (*)(void*)>("dbus_connection_unref");
    void* (*newCall)(const char*, const char*, const char*, const char*) = load<void* (*)(const char*, const char*, const char*, const char*)>("dbus_message_new_method_call");
    void* (*newReturn)(void*) = load<void* (*)(void*)>("dbus_message_new_method_return");
    void (*unrefMessage)(void*) = load<void (*)(void*)>("dbus_message_unref");
    unsigned int (*isCall)(void*, const char*, const char*) = load<unsigned int (*)(void*, const char*, const char*)>("dbus_message_is_method_call");
    void (*initAppend)(void*, BusIterator*) = load<void (*)(void*, BusIterator*)>("dbus_message_iter_init_append");
    unsigned int (*append)(BusIterator*, int, const void*) = load<unsigned int (*)(BusIterator*, int, const void*)>("dbus_message_iter_append_basic");
    unsigned int (*initRead)(void*, BusIterator*) = load<unsigned int (*)(void*, BusIterator*)>("dbus_message_iter_init");
    int (*argumentType)(BusIterator*) = load<int (*)(BusIterator*)>("dbus_message_iter_get_arg_type");
    void (*recurse)(BusIterator*, BusIterator*) = load<void (*)(BusIterator*, BusIterator*)>("dbus_message_iter_recurse");
    unsigned int (*next)(BusIterator*) = load<unsigned int (*)(BusIterator*)>("dbus_message_iter_next");
    void (*basic)(BusIterator*, void*) = load<void (*)(BusIterator*, void*)>("dbus_message_iter_get_basic");
    void* (*sendAndBlock)(void*, void*, int, BusError*) = load<void* (*)(void*, void*, int, BusError*)>("dbus_connection_send_with_reply_and_block");
    unsigned int (*send)(void*, void*, std::uint32_t*) = load<unsigned int (*)(void*, void*, std::uint32_t*)>("dbus_connection_send");
    void (*flush)(void*) = load<void (*)(void*)>("dbus_connection_flush");
    unsigned int (*readWrite)(void*, int) = load<unsigned int (*)(void*, int)>("dbus_connection_read_write");
    void* (*pop)(void*) = load<void* (*)(void*)>("dbus_connection_pop_message");

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};
};

//----------------------------------------------------------------//
/* TOOLS */

// Loaded once, nullptr when the library is not installed
_cold static BusLibrary* library(std::string& error)
{
    static std::string failure;
    static const std::unique_ptr<BusLibrary> loaded = [](void) -> std::unique_ptr<BusLibrary> {
        try {
            std::unique_ptr<BusLibrary> bus = std::make_unique<BusLibrary>();
            (void)bus->threadsInit();
            return bus;
        } catch (const utils::exception::IException& e) {
            failure = "libdbus-1 is not installed";
            return nullptr;
        }
    }();

    if (!loaded) error = failure;
    return loaded.get();
}

_cold static std::vector<x::desktop::BusValue> read_values(BusLibrary& bus, BusIterator& it)
{
    std::vector<x::desktop::BusValue> values;

    for (int type = bus.argumentType(&it); type != TYPE_INVALID; type = bus.argumentType(&it)) {
        x::desktop::BusValue value;
        BusBasic basic = {};

        if (type == TYPE_ARRAY || type == TYPE_STRUCT || type == TYPE_VARIANT || type == TYPE_DICT_ENTRY) {
            BusIterator inner = {};
            bus.recurse(&it, &inner);
            value.items = read_values(bus, inner);
        } else {
            bus.basic(&it, &basic);
            switch (type) {
                case TYPE_STRING:
                case TYPE_OBJECT_PATH:
                case TYPE_SIGNATURE: value.text = basic.text; break;
                case TYPE_BOOLEAN:   value.number = basic.u32; break;
                case TYPE_INT32:     value.number = basic.i32; break;
                case 'u':            value.number = basic.u32; break;
                case 'n':            value.number = basic.i16; break;
                case 'q':            value.number = basic.u16; break;
                case 'y':            value.number = basic.byte; break;
                default:             value.number = basic.i64; break;
            }
        }
        values.push_back(std::move(value));
        (void)bus.next(&it);
    }
    return values;
}

_cold static std::vector<x::desktop::BusValue> values_of(BusLibrary& bus, void* message)
{
    BusIterator it = {};

    if (bus.initRead(message, &it) == 0) return {};
    return read_values(bus, it);
}

_cold static void append_argument(BusLibrary& bus, BusIterator& it, const x::desktop::BusArgument& argument)
{
    if (const std::string* text = std::get_if<std::string>(&argument)) {
        const char* value = text->c_str();
        (void)bus.append(&it, TYPE_STRING, &value);
    } else if (const std::int32_t* number = std::get_if<std::int32_t>(&argument)) {
        (void)bus.append(&it, TYPE_INT32, number);
    } else {
        (void)bus.append(&it, TYPE_UINT64, std::get_if<std::uint64_t>(&argument));
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

std::unique_ptr<x::desktop::SessionBus> x::desktop::connect_session_bus(std::string& error)
{
    BusLibrary* bus = library(error);
    BusError failure = {};
    void* connection = nullptr;

    if (bus == nullptr) return nullptr;
    bus->errorInit(&failure);
    connection = bus->busGet(BUS_SESSION, &failure);
    if (connection == nullptr) {
        error = std::string("no session bus: ") + (failure.message != nullptr ? failure.message : "unknown reason");
        bus->errorFree(&failure);
        return nullptr;
    }
    bus->errorFree(&failure);
    bus->exitOnDisconnect(connection, 0); // a closed bus must not end the application
    return std::make_unique<x::desktop::SessionBus>(connection);
}

x::desktop::SessionBus::~SessionBus() noexcept
{
    std::string error;
    BusLibrary* bus = library(error);

    if (bus == nullptr || this->_connection == nullptr) return;
    bus->close(this->_connection);
    bus->unrefConnection(this->_connection);
}

std::optional<std::vector<x::desktop::BusValue>> x::desktop::SessionBus::call(const x::desktop::BusMethod& method, const std::vector<x::desktop::BusArgument>& arguments, std::string& error)
{
    BusLibrary* bus = library(error);
    BusError failure = {};
    BusIterator it = {};

    if (bus == nullptr) return std::nullopt;

    void* message = bus->newCall(method.destination.c_str(), method.path.c_str(), method.interface.c_str(), method.member.c_str());
    if (message == nullptr) {
        error = "invalid D-Bus method " + method.interface + "." + method.member;
        return std::nullopt;
    }
    bus->initAppend(message, &it);
    for (const x::desktop::BusArgument& argument: arguments)
        append_argument(*bus, it, argument);

    bus->errorInit(&failure);
    void* reply = bus->sendAndBlock(this->_connection, message, CALL_TIMEOUT, &failure);
    bus->unrefMessage(message);
    if (reply == nullptr) {
        error = method.member + ": " + (failure.message != nullptr ? failure.message : "no answer");
        bus->errorFree(&failure);
        return std::nullopt;
    }
    bus->errorFree(&failure);

    std::vector<x::desktop::BusValue> values = values_of(*bus, reply);
    bus->unrefMessage(reply);
    return values;
}

std::optional<std::vector<x::desktop::BusValue>> x::desktop::SessionBus::serve(const std::string& interface, const std::string& member, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    std::string error;
    BusLibrary* bus = library(error);

    if (bus == nullptr) return std::nullopt;
    while (std::chrono::steady_clock::now() < deadline) {
        void* message = bus->pop(this->_connection);
        if (message == nullptr) {
            if (bus->readWrite(this->_connection, 20) == 0) break; // disconnected
            continue;
        }
        if (bus->isCall(message, interface.c_str(), member.c_str()) == 0) {
            bus->unrefMessage(message);
            continue;
        }

        std::vector<x::desktop::BusValue> values = values_of(*bus, message);
        void* reply = bus->newReturn(message);
        if (reply != nullptr) {
            (void)bus->send(this->_connection, reply, nullptr);
            bus->flush(this->_connection);
            bus->unrefMessage(reply);
        }
        bus->unrefMessage(message);
        return values;
    }
    return std::nullopt;
}

std::string x::desktop::SessionBus::uniqueName(void) const
{
    std::string error;
    BusLibrary* bus = library(error);
    const char* name = bus != nullptr ? bus->uniqueName(this->_connection) : nullptr;

    return name != nullptr ? name : "";
}
