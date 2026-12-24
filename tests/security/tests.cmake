x_tests(security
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
        tls/web.cpp

        ## pairing
        pairing/code.cpp
        pairing/PairingCode.cpp
        pairing/DeviceRegistry.cpp
        pairing/transcript.cpp
        pairing/HostAuth.cpp
        pairing/ClientAuth.cpp
        pairing/Pake.cpp
        pairing/KnownHosts.cpp
        pairing/Qr.cpp

        ## doctor
        doctor.cpp
    LIBRARIES
        x::testkit_security
)
