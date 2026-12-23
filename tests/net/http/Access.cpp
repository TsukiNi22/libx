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
##  @file Access.cpp

File Description:
##  Unit tests of Access
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/Access.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Access ------------------------------- */

class AccessTest: public ::testing::Test {
    protected:
        std::chrono::steady_clock::time_point _time{std::chrono::seconds(1000)};
        x::net::Access _access{"session", std::chrono::seconds(30), [this] {return this->_time;}};

        void SetUp(void) override
        {
            this->_access.bind(8080);
        }

        _nodiscard x::net::Request request(const std::string& method, const std::string& host, const std::string& origin, const std::string& session) const
        {
            x::net::Request request;

            request.method = method;
            request.headers["host"] = host;
            if (!origin.empty()) request.headers["origin"] = origin;
            request.headers["cookie"] = "session=" + session;
            return request;
        }
};

TEST_F(AccessTest, TicketOnce)
{
    const std::string ticket = this->_access.issueTicket();
    const std::optional<std::string> session = this->_access.redeem(ticket);

    EXPECT_EQ(ticket.size(), 64u);
    ASSERT_TRUE(session.has_value());
    EXPECT_FALSE(this->_access.redeem(ticket).has_value());
    EXPECT_TRUE(this->_access.hasSession("other=1; session=" + *session));
    EXPECT_FALSE(this->_access.hasSession("session=wrong"));
    EXPECT_FALSE(this->_access.hasSession(""));
}

TEST_F(AccessTest, TicketDiesOnAWrongTry)
{
    const std::string ticket = this->_access.issueTicket();

    EXPECT_FALSE(this->_access.redeem("wrong").has_value());
    EXPECT_FALSE(this->_access.redeem(ticket).has_value());
    EXPECT_FALSE(this->_access.redeem("").has_value());
}

TEST_F(AccessTest, TicketExpires)
{
    const std::string ticket = this->_access.issueTicket();

    this->_time += std::chrono::seconds(31);
    EXPECT_FALSE(this->_access.redeem(ticket).has_value());
}

TEST_F(AccessTest, Requests)
{
    const std::string session = this->_access.redeem(this->_access.issueTicket()).value_or("");

    EXPECT_TRUE(this->_access.allows(this->request("GET", "127.0.0.1:8080", "", session)));
    EXPECT_TRUE(this->_access.allows(this->request("POST", "LocalHost:8080", "http://localhost:8080", session)));
    EXPECT_FALSE(this->_access.allows(this->request("POST", "localhost:8080", "", session))); // origin required to change
    EXPECT_FALSE(this->_access.allows(this->request("GET", "evil.test:8080", "", session))); // DNS rebinding
    EXPECT_FALSE(this->_access.allows(this->request("GET", "localhost:8080", "http://evil.test", session)));
    EXPECT_FALSE(this->_access.allows(this->request("GET", "localhost:8080", "", "wrong")));
}

TEST_F(AccessTest, Cookie)
{
    EXPECT_EQ(this->_access.setCookie("value"), "session=value; HttpOnly; SameSite=Strict; Path=/");
    EXPECT_EQ(this->_access.setCookie("value", true), "session=value; HttpOnly; SameSite=Strict; Path=/; Secure");
}

TEST_F(AccessTest, Revoked)
{
    const std::string session = this->_access.redeem(this->_access.issueTicket()).value_or("");

    this->_access.revoke();
    EXPECT_FALSE(this->_access.hasSession("session=" + session));
    EXPECT_EQ(this->_access.issueTicket(), "");
    EXPECT_FALSE(this->_access.redeem("").has_value());
}

TEST_F(AccessTest, SessionOpenedByTheApplication)
{
    const std::string ticket = this->_access.issueTicket();
    const std::string session = this->_access.openSession();

    EXPECT_EQ(session.size(), 64u);
    EXPECT_NE(session, this->_access.openSession());
    EXPECT_TRUE(this->_access.hasSession("session=" + session));
    EXPECT_TRUE(this->_access.redeem(ticket).has_value()); // the pending ticket is left as it is
    this->_access.revoke();
    EXPECT_FALSE(this->_access.hasSession("session=" + session));
    EXPECT_EQ(this->_access.openSession(), "");
    EXPECT_FALSE(this->_access.hasSession("session="));
}
