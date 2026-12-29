# x::security: crypto, secrets, TLS and pairing
set(x_security_libraries OpenSSL::SSL OpenSSL::Crypto)
if(WIN32)
    list(APPEND x_security_libraries crypt32)
endif()

x_section(security
    SOURCES
        ## crypto
        crypto/bytes.cpp
        crypto/random.cpp
        crypto/hash.cpp
        crypto/aead.cpp
        crypto/signature.cpp
        crypto/SecretStore.cpp

        ## tls
        tls/Certificate.cpp
        tls/Context.cpp
        tls/Session.cpp
        tls/words.cpp

        ## pairing
        pairing/code.cpp
        pairing/PairingCode.cpp
        pairing/DeviceRegistry.cpp
        pairing/transcript.cpp
        pairing/HostAuth.cpp
        pairing/ClientAuth.cpp
        pairing/Pake.cpp
        pairing/botan/botan_all_${X_PLATFORM}.cpp # vendored Botan: botan_all_linux.cpp, botan_all_windows.cpp
        pairing/KnownHosts.cpp
        pairing/Qr.cpp
        pairing/qrcodegen/qrcodegen.cpp

        ## doctor
        doctor.cpp

        ## platform
        platform/${X_PLATFORM}/system.cpp
        platform/${X_PLATFORM}/authorities.cpp

    DEPENDS
        x::app
        utils::utils
    PRIVATE_DEPENDS
        ${x_security_libraries}
    FIND
        "OpenSSL 3.0"
    PLATFORMS
        linux
        windows
    REQUIRES_RPM
        openssl-devel
    REQUIRES_DEB
        libssl-dev
    REQUIRES_ARCH
        openssl
)

# vendored code: not the warnings of libx, and always optimized without the sanitizers (unoptimized and instrumented, one
# pairing takes longer than the other side waits)
if(TARGET x_security)
    set_source_files_properties("${CMAKE_CURRENT_LIST_DIR}/pairing/botan/botan_all_${X_PLATFORM}.cpp"
        PROPERTIES COMPILE_OPTIONS "-w;-O2;-fno-sanitize=all")
endif()
