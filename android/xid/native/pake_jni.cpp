/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file pake_jni.cpp

File Description:
##  Botan seen from Java: the typed code (x::security::PakeClient of libx) and Argon2id of the scanned one
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/Pake.hpp"
#include "x/security/crypto/hash.hpp"
#include "botan_all.h"
#include <string>
#include <jni.h>
#include <span>

//----------------------------------------------------------------//
/* FUNCTION */
// The one function of libx the PAKE takes from its OpenSSL side, not built for the phone
_hot _nodiscard x::security::Bytes x::security::sha256(std::string_view data)
{
    const std::unique_ptr<Botan::HashFunction> hash = Botan::HashFunction::create_or_throw("SHA-256");
    const Botan::secure_vector<std::uint8_t> digest = hash->process(reinterpret_cast<const std::uint8_t*>(data.data()), data.size());

    return {digest.begin(), digest.end()};
}

_nodiscard static std::string bytes_of(JNIEnv* environment, const jbyteArray array)
{
    std::string bytes(static_cast<std::size_t>(environment->GetArrayLength(array)), '\0');

    environment->GetByteArrayRegion(array, 0, static_cast<jsize>(bytes.size()), reinterpret_cast<jbyte*>(bytes.data()));
    return bytes;
}

_nodiscard static std::string text_of(JNIEnv* environment, const jstring string)
{
    const char* characters = environment->GetStringUTFChars(string, nullptr);
    const std::string text = characters ? characters : "";

    if (characters) environment->ReleaseStringUTFChars(string, characters);
    return text;
}

// null: the exchange failed
_nodiscard static jbyteArray array_of(JNIEnv* environment, const std::string& bytes)
{
    if (bytes.empty()) return nullptr;

    const jbyteArray array = environment->NewByteArray(static_cast<jsize>(bytes.size()));

    if (array) environment->SetByteArrayRegion(array, 0, static_cast<jsize>(bytes.size()), reinterpret_cast<const jbyte*>(bytes.data()));
    return array;
}

_nodiscard static x::security::PakeClient& client_of(const jlong handle)
{
    return *reinterpret_cast<x::security::PakeClient*>(handle);
}

//----------------------------------------------------------------//
/* PROTOTYPE */
// Called by Java: C names
extern "C" {
JNIEXPORT jbyteArray JNICALL Java_io_github_tsukini22_x_xid_Pake_argon2id(JNIEnv* environment, jclass, jbyteArray secret, jbyteArray salt);
JNIEXPORT jlong JNICALL Java_io_github_tsukini22_x_xid_Pake_create(JNIEnv* environment, jclass, jstring code, jbyteArray context, jstring device, jstring computer);
JNIEXPORT jbyteArray JNICALL Java_io_github_tsukini22_x_xid_Pake_start(JNIEnv* environment, jclass, jlong handle);
JNIEXPORT jbyteArray JNICALL Java_io_github_tsukini22_x_xid_Pake_finish(JNIEnv* environment, jclass, jlong handle, jbyteArray answer);
JNIEXPORT jbyteArray JNICALL Java_io_github_tsukini22_x_xid_Pake_key(JNIEnv* environment, jclass, jlong handle);
JNIEXPORT void JNICALL Java_io_github_tsukini22_x_xid_Pake_release(JNIEnv* environment, jclass, jlong handle);
}

//----------------------------------------------------------------//
/* JNI */
// No C++ exception may cross into Java

// The cost is that of x::security (x::security::Argon2Cost), the computer derives the same 32 bytes
jbyteArray Java_io_github_tsukini22_x_xid_Pake_argon2id(JNIEnv* environment, jclass, jbyteArray secret, jbyteArray salt)
{
    try {
        const x::security::Argon2Cost cost;
        const Botan::Argon2 argon2id(2, cost.memory, cost.iterations, cost.lanes); // family 2: Argon2id
        const std::string password = bytes_of(environment, secret);
        const std::string seed = bytes_of(environment, salt);
        std::string key(32, '\0');

        argon2id.hash(std::span<std::uint8_t>(reinterpret_cast<std::uint8_t*>(key.data()), key.size()), password,
            std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(seed.data()), seed.size()));
        return array_of(environment, key);
    } catch (...) {
        return nullptr;
    }
}

jlong Java_io_github_tsukini22_x_xid_Pake_create(JNIEnv* environment, jclass, jstring code, jbyteArray context, jstring device, jstring computer)
{
    try {
        const x::security::PakeBinding binding{bytes_of(environment, context), text_of(environment, device), text_of(environment, computer)};

        return reinterpret_cast<jlong>(new x::security::PakeClient(text_of(environment, code), binding));
    } catch (...) {
        return 0;
    }
}

jbyteArray Java_io_github_tsukini22_x_xid_Pake_start(JNIEnv* environment, jclass, jlong handle)
{
    try {
        return handle ? array_of(environment, client_of(handle).start()) : nullptr;
    } catch (...) {
        return nullptr;
    }
}

jbyteArray Java_io_github_tsukini22_x_xid_Pake_finish(JNIEnv* environment, jclass, jlong handle, jbyteArray answer)
{
    try {
        if (!handle) return nullptr;

        const std::optional<x::security::Bytes> confirmation = client_of(handle).finish(bytes_of(environment, answer));

        return confirmation ? array_of(environment, *confirmation) : nullptr;
    } catch (...) {
        return nullptr;
    }
}

jbyteArray Java_io_github_tsukini22_x_xid_Pake_key(JNIEnv* environment, jclass, jlong handle)
{
    return handle ? array_of(environment, client_of(handle).key()) : nullptr;
}

void Java_io_github_tsukini22_x_xid_Pake_release(JNIEnv*, jclass, jlong handle)
{
    delete reinterpret_cast<x::security::PakeClient*>(handle);
}
