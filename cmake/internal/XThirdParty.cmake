include_guard(GLOBAL)

# Both header only. MinGW has no package of them: the headers of the host are copied in the build tree
# (never /usr/include itself in a cross build)
find_path(X_NLOHMANN_HOST nlohmann/json.hpp PATHS /usr/include NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_path(X_TOML_HOST toml++/toml.hpp PATHS /usr/include NO_CMAKE_FIND_ROOT_PATH REQUIRED)

add_library(x_json INTERFACE)
if(WIN32)
    set(X_THIRDPARTY "${CMAKE_BINARY_DIR}/thirdparty")
    file(COPY "${X_NLOHMANN_HOST}/nlohmann" DESTINATION "${X_THIRDPARTY}/json")
    file(COPY "${X_TOML_HOST}/toml++" DESTINATION "${X_THIRDPARTY}/toml")
    target_include_directories(x_json SYSTEM INTERFACE $<BUILD_INTERFACE:${X_THIRDPARTY}/json>)
    set(X_TOML_INCLUDE "${X_THIRDPARTY}/toml")
else()
    set(X_TOML_INCLUDE "")
endif()
