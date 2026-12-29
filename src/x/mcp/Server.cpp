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
##  @file Server.cpp

File Description:
##  MCP server: JSON-RPC 2.0 over lines of a stream
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/Server.hpp"
#include <condition_variable>
#include <functional>
#include <algorithm>
#include <thread>
#include <vector>
#include <map>

static constexpr std::size_t CUT_HEAD = 4096; // bytes kept of a line over the limit, to read its id

// One call in its own thread, while serving
struct Worker {
    std::shared_ptr<std::atomic<bool>> done;
    std::jthread thread;
};

struct Calls {
    std::mutex lock;
    std::map<std::string, std::shared_ptr<std::atomic<bool>>> cancelled; // <id of the request, its flag>
};

// What a call in its thread needs of the server
struct Answering {
    std::function<std::optional<x::app::Value>(const x::app::Value&, x::mcp::Call)> handle;
    std::function<void(const x::app::Value&)> write;
    std::chrono::seconds heartbeat;
};

_nodiscard static x::app::Value response(const x::app::Value& id, x::app::Value result)
{
    return {{"jsonrpc", "2.0"}, {"id", id}, {"result", std::move(result)}};
}

_nodiscard static x::app::Value object_of(const x::app::Value& value, const char* key)
{
    const auto found = value.find(key);

    return found != value.end() && found->is_object() ? *found : x::app::Value::object();
}

_nodiscard static std::string string_of(const x::app::Value& value, const char* key)
{
    const auto found = value.find(key);

    return found != value.end() && found->is_string() ? found->get<std::string>() : std::string();
}

// The id of a message cut short, when it comes before what is too long; null else
_nodiscard static x::app::Value id_of(const std::string& head)
{
    x::app::Value id = nullptr;
    bool next = false;
    (void)x::app::Value::parse(head, [&id, &next](const int depth, const x::app::Value::parse_event_t event, x::app::Value& parsed) {
        if (depth != 1) return true;
        if (event == x::app::Value::parse_event_t::key) {
            next = parsed == "id";
        } else if (next && event == x::app::Value::parse_event_t::value) {
            id = parsed;
            next = false;
        }
        return true;
    }, false);
    return id;
}

// False at the end of the input; a line over the limit is cut to its head, over is then true
_nodiscard static bool read_line(std::istream& input, std::string& line, bool& over)
{
    std::streambuf* buffer = input.rdbuf();

    over = false;
    line.clear();
    while (true) {
        const int c = buffer->sbumpc();

        // End of the input, a last line without line break is kept
        if (c == std::char_traits<char>::eof()) return over || !line.empty();
        // End of the line
        if (c == '\n') return true;
        if (over) continue;
        line.push_back(static_cast<char>(c));
        if (line.size() > X_MCP_LINE_LIMIT) {
            over = true;
            line.resize(CUT_HEAD);
        }
    }
}

// The client gives up a request
static void cancel_call(Calls& calls, const x::app::Value& params)
{
    const std::lock_guard lock(calls.lock);

    if (!params.contains("requestId")) return;

    const auto found = calls.cancelled.find(params["requestId"].dump());

    if (found != calls.cancelled.end()) found->second->store(true);
}

// One "tools/call", its progress and its answer written
static void answer_call(const Answering& server, const x::app::Value& message, const std::shared_ptr<std::atomic<bool>>& cancelled)
{
    const x::app::Value meta = object_of(object_of(message, "params"), "_meta");
    const x::app::Value token = meta.contains("progressToken") ? meta["progressToken"] : x::app::Value();
    const std::shared_ptr<std::atomic<std::size_t>> count = std::make_shared<std::atomic<std::size_t>>(0);
    std::optional<x::app::Value> answer;
    x::mcp::Call call;

    call.cancelled = cancelled;
    if (!token.is_null()) {
        call.progress = [&server, token, count](const std::string& text) {
            const x::app::Value params = {{"progressToken", token}, {"progress", ++*count}, {"message", text}};

            server.write({{"jsonrpc", "2.0"}, {"method", "notifications/progress"}, {"params", params}});
        };
    }

    {
        std::mutex waiting;
        std::condition_variable_any condition;
        std::jthread heartbeat;

        // Progress of a long call, so the client keeps waiting
        if (call.progress && server.heartbeat.count() > 0) {
            heartbeat = std::jthread([&server, progress = call.progress, &waiting, &condition](std::stop_token stop) {
                std::unique_lock<std::mutex> lock(waiting);

                while (!condition.wait_for(lock, stop, server.heartbeat, [&stop] {return stop.stop_requested();}))
                    progress("still running");
            });
        }
        answer = server.handle(message, call);
    }

    // No answer to a request the client cancelled
    if (answer && !cancelled->load()) server.write(*answer);
}

_nodiscard x::app::Value x::mcp::rpc_error(const x::app::Value& id, const int code, std::string_view message)
{
    return {{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", code}, {"message", message}}}};
}

_nodiscard x::mcp::Policy x::mcp::Server::policy_(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_policy;
}

void x::mcp::Server::write_(const x::app::Value& message)
{
    const std::lock_guard lock(this->_lock);

    if (this->_write) this->_write(message);
}

_nodiscard std::optional<x::app::Value> x::mcp::Server::handle(const x::app::Value& message, x::mcp::Call call)
{
    if (!message.is_object()) return x::mcp::rpc_error(nullptr, -32600, "invalid request");

    const std::string method = string_of(message, "method");
    const auto identifier = message.find("id");

    // A notification, or an answer of the client: nothing to say
    if (identifier == message.end() || message.contains("result") || message.contains("error")) return std::nullopt;

    const x::app::Value& id = *identifier;
    const x::app::Value params = object_of(message, "params");

    if (method == "initialize") {
        const std::string protocol = string_of(params, "protocolVersion");
        x::app::Value result = {
            {"protocolVersion", protocol.empty() ? std::string(X_MCP_PROTOCOL) : protocol},
            {"capabilities", {{"tools", {{"listChanged", true}}}}},
            {"serverInfo", {{"name", this->_info.name}, {"version", this->_info.version}}},
        };

        if (!this->_info.instructions.empty()) result["instructions"] = this->_info.instructions;
        return response(id, std::move(result));
    }
    if (method == "ping") return response(id, x::app::Value::object());
    if (method == "tools/list") return response(id, {{"tools", this->_registry.list(this->policy_())}});
    if (method == "tools/call") {
        const std::string name = string_of(params, "name");

        if (name.empty()) return x::mcp::rpc_error(id, -32602, "missing tool name");
        if (params.contains("arguments")) call.arguments = params["arguments"];

        x::mcp::ToolResult outcome = this->_registry.call(name, call, this->policy_());
        x::app::Value result = {{"content", std::move(outcome.content)}};

        if (outcome.failed) result["isError"] = true;
        return response(id, std::move(result));
    }
    return x::mcp::rpc_error(id, -32601, "method not found: " + method);
}

int x::mcp::Server::serve(std::istream& input, std::ostream& output)
{
    Calls calls;
    const Answering answering = {
        .handle = [this](const x::app::Value& message, x::mcp::Call call) {return this->handle(message, std::move(call));},
        .write = [this](const x::app::Value& message) {this->write_(message);},
        .heartbeat = this->_info.heartbeat,
    };
    std::vector<Worker> workers; // after what they use: joined first
    std::string line;

    {
        const std::lock_guard lock(this->_lock);

        this->_write = [&output](const x::app::Value& message) {
            output << message.dump(-1, ' ', false, x::app::Value::error_handler_t::replace) << '\n' << std::flush;
        };
    }

    bool over = false;

    while (read_line(input, line, over)) {
        // Said, not dropped: its client waits for an answer
        if (over) {
            this->write_(x::mcp::rpc_error(id_of(line), -32600, "message over " + std::to_string(X_MCP_LINE_LIMIT) + " bytes"));
            continue;
        }
        const x::app::Value message = x::app::Value::parse(line, nullptr, false);

        if (message.is_discarded()) continue; // not JSON: skipped
        std::erase_if(workers, [](const Worker& worker) {return worker.done->load();});

        if (message.is_object() && string_of(message, "method") == "notifications/cancelled") {
            cancel_call(calls, object_of(message, "params"));
            continue;
        }

        if (!message.is_object() || string_of(message, "method") != "tools/call" || !message.contains("id")) {
            const std::optional<x::app::Value> answer = this->handle(message);

            if (answer) this->write_(*answer);
            continue;
        }

        // A call: its own thread, so the next messages (cancellation) are still read
        if (workers.size() >= std::max<std::size_t>(this->_info.maxCalls, 1)) {
            this->write_(x::mcp::rpc_error(message["id"], -32000, "too many calls at once"));
            continue;
        }

        const std::string key = message["id"].dump();
        const std::shared_ptr<std::atomic<bool>> done = std::make_shared<std::atomic<bool>>(false);
        const std::shared_ptr<std::atomic<bool>> cancelled = std::make_shared<std::atomic<bool>>(false);

        {
            const std::lock_guard lock(calls.lock);

            calls.cancelled[key] = cancelled;
        }

        workers.push_back({done, std::jthread([&answering, &calls, message, key, done, cancelled] {
            answer_call(answering, message, cancelled);
            {
                const std::lock_guard lock(calls.lock);

                calls.cancelled.erase(key);
            }
            done->store(true);
        })});
    }

    // End of the input: the calls are cancelled, then waited for
    {
        const std::lock_guard lock(calls.lock);

        for (const auto &[_, cancelled]: calls.cancelled)
            cancelled->store(true);
    }
    workers.clear();

    const std::lock_guard lock(this->_lock);

    this->_write = nullptr;
    return 0;
}

void x::mcp::Server::setPolicy(const x::mcp::Policy& policy)
{
    {
        const std::lock_guard lock(this->_lock);

        this->_policy = policy;
    }
    this->toolsChanged();
}

void x::mcp::Server::toolsChanged(void)
{
    this->write_({{"jsonrpc", "2.0"}, {"method", "notifications/tools/list_changed"}});
}
