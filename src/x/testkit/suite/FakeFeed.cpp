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
##  @file FakeFeed.cpp

File Description:
##  Signed release feed made for a test
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/suite/FakeFeed.hpp"
#include "x/app/paths/files.hpp"
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <format>
#include <array>

static constexpr const char* FEED_URL = "https://releases.test/updates.json";

static void require(const bool condition)
{
    if (!condition) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "FakeFeed: OpenSSL failed");
}

static std::string sha256_hex(std::string_view data)
{
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest{};
    std::size_t size = 0;
    std::string text;

    require(EVP_Q_digest(nullptr, "SHA256", nullptr, data.data(), data.size(), digest.data(), &size) == 1);
    for (std::size_t i = 0; i < size; ++i)
        text += std::format("{:02x}", digest[i]);
    return text;
}

x::testkit::FakeFeed::FakeFeed(void)
: _key{EVP_PKEY_Q_keygen(nullptr, nullptr, "ED25519"), &EVP_PKEY_free}
{
    require(this->_key != nullptr);
}

void x::testkit::FakeFeed::serve(const std::string& url, std::string content)
{
    this->_files.insert_or_assign(url, std::move(content));
}

void x::testkit::FakeFeed::publish(const x::app::Value& feed)
{
    const std::string content = feed.dump();

    this->serve(FEED_URL, content);
    this->serve(std::string(FEED_URL) + ".sig", this->sign(content));
}

x::app::Value x::testkit::FakeFeed::publishAsset(const std::string& name, const std::string& content)
{
    const std::string url = "https://releases.test/" + name;

    this->serve(url, content);
    return {{"name", name}, {"url", url}, {"sha256", sha256_hex(content)}, {"size", content.size()}};
}

std::string x::testkit::FakeFeed::sign(std::string_view data) const
{
    const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), &EVP_MD_CTX_free);
    std::array<unsigned char, 64> signature{};
    std::size_t size = signature.size();

    require(context && EVP_DigestSignInit(context.get(), nullptr, nullptr, nullptr, this->_key.get()) == 1);
    require(EVP_DigestSign(context.get(), signature.data(), &size, reinterpret_cast<const unsigned char*>(data.data()), data.size()) == 1);
    return {reinterpret_cast<const char*>(signature.data()), size};
}

std::string x::testkit::FakeFeed::publicKey(void) const
{
    const std::unique_ptr<BIO, decltype(&BIO_free)> output(BIO_new(BIO_s_mem()), &BIO_free);
    const char* text = nullptr;

    require(output && PEM_write_bio_PUBKEY(output.get(), this->_key.get()) == 1);
    const long size = BIO_get_mem_data(output.get(), &text);
    return {text, static_cast<std::size_t>(size)};
}

x::suite::Fetch x::testkit::FakeFeed::fetch(void)
{
    return [this](const std::string& url, const std::size_t limit) -> std::optional<std::string> {
        this->_requests.push_back(url);

        const std::map<std::string, std::string>::const_iterator it = this->_files.find(url);
        if (it == this->_files.end() || it->second.size() > limit) return std::nullopt;
        return it->second;
    };
}

x::suite::Download x::testkit::FakeFeed::download(void)
{
    return [fetch = this->fetch()](const std::string& url, const std::filesystem::path& file, const std::uint64_t limit) {
        const std::optional<std::string> content = fetch(url, static_cast<std::size_t>(limit));
        if (!content.has_value()) return false;
        x::app::write_file(file, *content);
        return true;
    };
}

x::suite::FeedSource x::testkit::FakeFeed::source(void) const
{
    return {FEED_URL, this->publicKey()};
}
