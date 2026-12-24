# x::suite: what every application tells and asks the suite: manifest, status, signed update check
include_guard(GLOBAL)

x_section(suite
    SOURCES
        manifest/Manifest.cpp
        status/version.cpp
        status/Status.cpp
        update/feed.cpp
        update/fetch.cpp
        update/update.cpp
        doctor.cpp
        platform/${X_PLATFORM}/installed.cpp
        platform/${X_PLATFORM}/probe.cpp
    DEPENDS x::app utils::utils
    PRIVATE_DEPENDS x::security
    PLATFORMS linux windows
)
