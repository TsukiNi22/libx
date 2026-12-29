/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file delivery.cpp

File Description:
##  Outbox, Inbox and Backoff: sending which is acknowledged once written
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/delivery.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <exception>
#include <random>

//----------------------------------------------------------------//
/* DEFINE */
static constexpr std::string_view HEX = "0123456789abcdef";

_nodiscard static std::string random_name(void)
{
    std::random_device device;
    std::string name;

    for (std::size_t i = 0; i < 4; ++i) {
        std::uint32_t bits = static_cast<std::uint32_t>(device());

        for (std::size_t digit = 0; digit < 8; ++digit, bits >>= 4U) name += HEX[bits & 0xFU];
    }
    return name;
}

// The member when it is there with this type, else `missing`
_nodiscard static std::string text_member(const x::app::Value& object, const char* key, const std::string& missing = {})
{
    const x::app::Value::const_iterator member = object.find(key);

    return member != object.end() && member->is_string() ? member->get<std::string>() : missing;
}

_nodiscard static std::uint64_t number_member(const x::app::Value& object, const char* key)
{
    const x::app::Value::const_iterator member = object.find(key);

    return member != object.end() && member->is_number_unsigned() ? member->get<std::uint64_t>() : 0;
}

// Never empty nor broken: an acknowledgement without "error" says written
_nodiscard static std::string reason(const std::string_view why)
{
    return !why.empty() && x::app::is_utf8(why) ? std::string(why) : "failed";
}

_nodiscard static x::app::Value acknowledgement(const std::string& sender, const std::uint64_t number)
{
    return x::app::Value{{"t", "x-ack"}, {"s", sender}, {"n", number}};
}

//----------------------------------------------------------------//
/* OUTBOX */
x::app::Outbox::Outbox(const x::app::DeliveryLimits& limits):
    _limits(limits),
    _sender(random_name())
{}

std::uint64_t x::app::Outbox::push(std::string data)
{
    if (!x::app::is_utf8(data))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a message is not UTF-8");
    if (data.size() > this->_limits.message || data.size() > this->_limits.queued - std::min(this->_bytes, this->_limits.queued))
        throw utils::exception::ErrorException(utils::exception::InternalCode::OutOfBounds, "too much to send");
    this->_bytes += data.size();
    this->_items.push_back({this->_next, std::move(data)});
    return this->_next++;
}

std::optional<x::app::Value> x::app::Outbox::next(void)
{
    if (this->_item >= this->_items.size()) return std::nullopt;

    const Item& item = this->_items[this->_item];
    const std::string_view rest = std::string_view(item.data).substr(this->_offset);
    const std::vector<std::string_view> parts = x::app::utf8_parts(rest.substr(0, this->_limits.part + 4), this->_limits.part);
    const std::string_view part = parts.empty() ? std::string_view{} : parts.front(); // an empty message has one part
    x::app::Value frame{{"t", "x-msg"}, {"s", this->_sender}, {"n", item.number}, {"p", this->_part}, {"data", std::string(part)}};

    this->_offset += part.size();
    ++this->_part;
    if (this->_offset >= item.data.size()) {
        frame["end"] = true;
        ++this->_item;
        this->_offset = 0;
        this->_part = 0;
    }
    return frame;
}

std::optional<x::app::Delivery> x::app::Outbox::acknowledge(const x::app::Value& received)
{
    if (!received.is_object() || text_member(received, "t") != "x-ack" || text_member(received, "s") != this->_sender)
        return std::nullopt;

    const std::uint64_t number = number_member(received, "n");
    const std::deque<Item>::iterator found = std::ranges::find(this->_items, number, &Item::number);

    if (found == this->_items.end()) return std::nullopt; // told twice

    const std::size_t index = static_cast<std::size_t>(found - this->_items.begin());
    x::app::Delivery delivery{number, std::move(found->data), text_member(received, "error")};

    this->_bytes -= delivery.data.size();
    this->_items.erase(found);
    if (index < this->_item) --this->_item;
    else if (index == this->_item) {
        this->_offset = 0;
        this->_part = 0;
    }
    return delivery;
}

std::vector<std::string> x::app::Outbox::unsent(void) const
{
    std::vector<std::string> messages;

    for (const Item& item: this->_items) messages.push_back(item.data);
    return messages;
}

x::app::Value x::app::Outbox::save(void) const
{
    x::app::Value items = x::app::Value::array();

    for (const Item& item: this->_items) items.push_back({{"n", item.number}, {"data", item.data}});
    return x::app::Value{{"s", this->_sender}, {"next", this->_next}, {"items", std::move(items)}};
}

void x::app::Outbox::restore(const x::app::Value& state)
{
    const bool whole = state.is_object() && !text_member(state, "s").empty() && number_member(state, "next") != 0
        && state.contains("items") && state.at("items").is_array();
    std::deque<Item> items;
    std::size_t bytes = 0;

    if (!whole) throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not the state of an Outbox");
    for (const x::app::Value& item: state.at("items")) {
        if (!item.is_object() || number_member(item, "n") == 0 || !item.contains("data") || !item.at("data").is_string())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not a message of an Outbox");
        items.push_back({number_member(item, "n"), item.at("data").get<std::string>()});
        bytes += items.back().data.size();
    }
    this->_sender = text_member(state, "s");
    this->_next = number_member(state, "next");
    this->_items = std::move(items);
    this->_bytes = bytes;
    this->reconnected();
}

//----------------------------------------------------------------//
/* INBOX */
x::app::Inbox::Inbox(const x::app::DeliveryLimits& limits):
    _limits(limits)
{}

x::app::Inbox::Sender& x::app::Inbox::sender_(const std::string& name)
{
    const std::deque<Sender>::iterator found = std::ranges::find(this->_senders, name, &Sender::name);

    if (found == this->_senders.end()) {
        if (this->_senders.size() >= X_DELIVERY_STREAMS) this->_senders.pop_back();
        this->_senders.push_front({.name = name});
    } else
        std::rotate(this->_senders.begin(), found, found + 1);
    return this->_senders.front();
}

std::optional<x::app::Value> x::app::Inbox::receive(const x::app::Value& received,
    const std::function<void(std::string_view data)>& write)
{
    if (!received.is_object()) return std::nullopt;

    const std::string type = text_member(received, "t");

    if (type == "x-ping") return x::app::Value{{"t", "x-pong"}};

    const std::string name = text_member(received, "s");
    const std::uint64_t number = number_member(received, "n");
    const std::uint64_t part = number_member(received, "p");
    const x::app::Value::const_iterator data = received.find("data");

    if (type != "x-msg" || name.empty() || name.size() > 64 || number == 0 || data == received.end() || !data->is_string())
        return std::nullopt;

    Sender& sender = this->sender_(name);
    const x::app::Value::const_iterator end = received.find("end");
    const bool last = end != received.end() && end->is_boolean() && end->get<bool>();

    // What answers a part with more to come: a long message on a slow connection keeps both sides heard
    const x::app::Value heard{{"t", "x-pong"}};

    // Written already, its acknowledgement was lost: said again, not written again
    if (number <= sender.written) return std::optional<x::app::Value>{std::in_place, last ? acknowledgement(name, number) : heard}; // plain: ambiguous for Clang 23
    if (part == 0) {
        sender.number = number;
        sender.part = 0;
        sender.data.clear();
    }
    // A part missing: dropped, the sender gets no acknowledgement and writes the message again
    if (number != sender.number || part != sender.part) return std::nullopt;

    const std::string& text = data->get_ref<const std::string&>();

    if (text.size() > this->_limits.message - std::min(sender.data.size(), this->_limits.message)) {
        x::app::Value refusal = acknowledgement(name, number);

        refusal["error"] = "too long";
        sender.number = 0;
        sender.data.clear();
        return refusal;
    }
    sender.data += text;
    ++sender.part;
    if (!last) return std::optional<x::app::Value>{std::in_place, heard};

    x::app::Value reply = acknowledgement(name, number);

    try {
        write(sender.data);
        sender.written = number;
    } catch (const utils::exception::IException& error) {
        reply["error"] = reason(*error.info() != '\0' ? error.info() : error.what());
    } catch (const std::exception& error) {
        reply["error"] = reason(error.what());
    }
    sender.number = 0;
    sender.data.clear();
    return reply;
}

x::app::Value x::app::Inbox::save(void) const
{
    x::app::Value senders = x::app::Value::array();

    for (const Sender& sender: this->_senders) senders.push_back({{"s", sender.name}, {"written", sender.written}});
    return x::app::Value{{"senders", std::move(senders)}};
}

void x::app::Inbox::restore(const x::app::Value& state)
{
    std::deque<Sender> senders;

    if (!state.is_object() || !state.contains("senders") || !state.at("senders").is_array())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not the state of an Inbox");
    for (const x::app::Value& sender: state.at("senders")) {
        if (!sender.is_object() || text_member(sender, "s").empty())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "not a sender of an Inbox");
        if (senders.size() < X_DELIVERY_STREAMS)
            senders.push_back({.name = text_member(sender, "s"), .written = number_member(sender, "written")});
    }
    this->_senders = std::move(senders);
}

//----------------------------------------------------------------//
/* BACKOFF */
x::app::Backoff::Backoff(const std::chrono::milliseconds first, const std::chrono::milliseconds most):
    _first(std::min(first, most)),
    _most(most),
    _next(_first)
{}

std::chrono::milliseconds x::app::Backoff::next(void)
{
    const std::chrono::milliseconds delay = this->_next;

    this->_next = std::min(this->_next * 2, this->_most);
    return delay;
}
