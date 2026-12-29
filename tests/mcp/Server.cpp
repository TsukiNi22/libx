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
##  Unit tests of Server
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/net/fake.hpp"
#include "x/mcp/Server.hpp"
#include <condition_variable>
#include <gtest/gtest.h>
#include <sstream>
#include <thread>

/* ------------------------------- Server ------------------------------- */

// Input of serve() fed by the test, blocking until the next line or the end
class Feed: public std::streambuf {
    private:
        std::mutex _lock;
        std::condition_variable _changed;
        std::string _waiting;
        std::string _area;
        bool _closed = false;
    protected:
        int_type underflow(void) override
        {
            std::unique_lock<std::mutex> lock(this->_lock);

            this->_changed.wait(lock, [this] {return this->_closed || !this->_waiting.empty();});
            if (this->_waiting.empty()) return traits_type::eof();
            this->_area = std::exchange(this->_waiting, std::string());
            this->setg(this->_area.data(), this->_area.data(), this->_area.data() + this->_area.size());
            return traits_type::to_int_type(this->_area.front());
        }
    public:
        void send(const x::app::Value& message)
        {
            const std::lock_guard lock(this->_lock);

            this->_waiting += message.dump() + "\n";
            this->_changed.notify_all();
        }

        void close(void)
        {
            const std::lock_guard lock(this->_lock);

            this->_closed = true;
            this->_changed.notify_all();
        }
};

// Output of serve() read by the test while it is written
class Sink: public std::streambuf {
    private:
        std::mutex _lock;
        std::string _text;
    protected:
        int_type overflow(int_type c) override
        {
            const std::lock_guard lock(this->_lock);

            if (!traits_type::eq_int_type(c, traits_type::eof())) this->_text.push_back(traits_type::to_char_type(c));
            return traits_type::not_eof(c);
        }

        std::streamsize xsputn(const char* data, std::streamsize size) override
        {
            const std::lock_guard lock(this->_lock);

            this->_text.append(data, static_cast<std::size_t>(size));
            return size;
        }
    public:
        _nodiscard std::string text(void)
        {
            const std::lock_guard lock(this->_lock);

            return this->_text;
        }
};

_nodiscard static x::app::Value request(const int id, const std::string& method, const x::app::Value& params = x::app::Value::object())
{
    return {{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}};
}

class ServerTest: public ::testing::Test {
    protected:
        x::mcp::Registry _registry;
        std::atomic<bool> _started = false;
        std::atomic<bool> _cancelled = false;
        std::atomic<bool> _release = false;
        Feed _feed;
        Sink _sink;
        std::istream _input{&this->_feed};
        std::ostream _output{&this->_sink};

        void SetUp(void) override
        {
            x::mcp::Tool quick;
            x::mcp::Tool slow;

            quick.name = "quick";
            quick.level = x::mcp::Level::Read;
            quick.handler = [](const x::mcp::Call& call) {
                if (call.progress) call.progress("half");
                return x::mcp::ToolResult::text("done");
            };
            slow.name = "slow";
            slow.level = x::mcp::Level::Read;
            slow.handler = [this](const x::mcp::Call& call) {
                this->_started = true;
                (void)x::testkit::wait_for([this, &call] {return this->_release || call.cancelled->load();});
                this->_cancelled = call.cancelled->load();
                return x::mcp::ToolResult::text("slow done");
            };
            this->_registry.add(std::move(quick));
            this->_registry.add(std::move(slow));
        }

        _nodiscard bool written(const std::string& part)
        {
            return x::testkit::wait_for([this, &part] {return this->_sink.text().find(part) != std::string::npos;});
        }
};

TEST_F(ServerTest, Handle)
{
    x::mcp::Server server({.name = "test", .version = "1.0", .instructions = "be kind"}, this->_registry);
    const x::app::Value hello = server.handle(request(1, "initialize", {{"protocolVersion", "2024-11-05"}})).value_or(x::app::Value());

    EXPECT_EQ(hello["result"]["protocolVersion"], "2024-11-05");
    EXPECT_EQ(hello["result"]["serverInfo"]["name"], "test");
    EXPECT_EQ(hello["result"]["instructions"], "be kind");
    EXPECT_EQ(server.handle(request(2, "initialize")).value_or(x::app::Value())["result"]["protocolVersion"], X_MCP_PROTOCOL);
    EXPECT_EQ(server.handle(request(3, "ping")).value_or(x::app::Value())["id"], 3);
    EXPECT_EQ(server.handle(request(4, "tools/list")).value_or(x::app::Value())["result"]["tools"].size(), 2u);

    const x::app::Value called = server.handle(request(5, "tools/call", {{"name", "quick"}})).value_or(x::app::Value());

    EXPECT_EQ(called["result"]["content"][0]["text"], "done");
    EXPECT_FALSE(called["result"].contains("isError"));
    EXPECT_EQ(server.handle(request(6, "tools/call", {{"name", "absent"}})).value_or(x::app::Value())["result"]["isError"], true);
}

TEST_F(ServerTest, HandleErrors)
{
    x::mcp::Server server({.name = "test", .version = "1.0"}, this->_registry);

    EXPECT_EQ(server.handle(x::app::Value::array()).value_or(x::app::Value())["error"]["code"], -32600);
    EXPECT_EQ(server.handle(request(1, "absent")).value_or(x::app::Value())["error"]["code"], -32601);
    EXPECT_EQ(server.handle(request(2, "tools/call")).value_or(x::app::Value())["error"]["code"], -32602);
    EXPECT_FALSE(server.handle({{"jsonrpc", "2.0"}, {"method", "notifications/initialized"}}).has_value());
    EXPECT_FALSE(server.handle({{"jsonrpc", "2.0"}, {"id", 3}, {"result", {}}}).has_value());
}

TEST_F(ServerTest, Served)
{
    x::mcp::Server server({.name = "test", .version = "1.0"}, this->_registry);
    std::jthread serving([&] {EXPECT_EQ(server.serve(this->_input, this->_output), 0);});

    this->_feed.send("not an object");
    this->_feed.send(request(9, "ping", {{"long", std::string(X_MCP_LINE_LIMIT, 'a')}}));
    EXPECT_TRUE(this->written("\"id\":9"));
    EXPECT_TRUE(this->written("-32600"));
    this->_feed.send(request(1, "tools/call", {{"name", "quick"}, {"_meta", {{"progressToken", "t"}}}}));
    EXPECT_TRUE(this->written("\"id\":1"));
    EXPECT_TRUE(this->written("notifications/progress"));
    EXPECT_TRUE(this->written("\"message\":\"half\""));
    server.setPolicy({});
    EXPECT_TRUE(this->written("notifications/tools/list_changed"));
    this->_feed.close();
    serving.join();
}

TEST_F(ServerTest, Cancelled)
{
    x::mcp::Server server({.name = "test", .version = "1.0", .maxCalls = 1}, this->_registry);
    std::jthread serving([&] {(void)server.serve(this->_input, this->_output);});

    this->_feed.send(request(7, "tools/call", {{"name", "slow"}}));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_started.load();}));
    this->_feed.send(request(8, "tools/call", {{"name", "quick"}}));
    EXPECT_TRUE(this->written("too many calls at once"));
    this->_feed.send({{"jsonrpc", "2.0"}, {"method", "notifications/cancelled"}, {"params", {{"requestId", 7}}}});
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_cancelled.load();}));
    this->_feed.send(request(9, "ping"));
    EXPECT_TRUE(this->written("\"id\":9"));
    this->_feed.close();
    serving.join();
    EXPECT_EQ(this->_sink.text().find("\"id\":7"), std::string::npos);
}

TEST_F(ServerTest, Heartbeat)
{
    x::mcp::Server server({.name = "test", .version = "1.0", .heartbeat = std::chrono::seconds(1)}, this->_registry);
    std::jthread serving([&] {(void)server.serve(this->_input, this->_output);});

    this->_feed.send(request(1, "tools/call", {{"name", "slow"}, {"_meta", {{"progressToken", 5}}}}));
    EXPECT_TRUE(this->written("still running"));
    this->_release = true;
    EXPECT_TRUE(this->written("slow done"));
    this->_feed.close();
    serving.join();
}

TEST_F(ServerTest, EndOfInputCancels)
{
    x::mcp::Server server({.name = "test", .version = "1.0"}, this->_registry);
    std::jthread serving([&] {(void)server.serve(this->_input, this->_output);});

    this->_feed.send(request(1, "tools/call", {{"name", "slow"}}));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_started.load();}));
    this->_feed.close();
    serving.join();
    EXPECT_TRUE(this->_cancelled);
}

TEST_F(ServerTest, LineOverTheLimit)
{
    x::mcp::Server server({.name = "test", .version = "1.0"}, this->_registry);
    std::stringstream input(std::string(X_MCP_LINE_LIMIT + 10, 'x') + "\n" + request(1, "ping").dump());
    std::stringstream output;

    EXPECT_EQ(server.serve(input, output), 0);
    EXPECT_NE(output.str().find("\"id\":1"), std::string::npos);
}
