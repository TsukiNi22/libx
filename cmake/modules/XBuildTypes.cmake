include_guard(GLOBAL)

# Build types of the x projects (same as libutils): Debug, Asan, Optimized (no Asan with MinGW)
# X_SANITIZE (ex: "address,undefined") adds the sanitizers to every type, for the checks
function(x_build_types TARGET_NAME)
    target_compile_options(${TARGET_NAME} PRIVATE
        $<$<CONFIG:Debug>:-g -ggdb3>
        $<$<CONFIG:Asan>:-g -ggdb3 -fno-omit-frame-pointer>
        $<$<CONFIG:Optimized>:-O3 -funroll-loops -pipe>
    )
    target_compile_definitions(${TARGET_NAME} PRIVATE $<$<CONFIG:Optimized>:NDEBUG>)
    if(NOT WIN32)
        target_compile_options(${TARGET_NAME} PRIVATE
            $<$<CONFIG:Asan>:-fsanitize=address>
            $<$<CONFIG:Optimized>:-fno-plt>
        )
        target_link_options(${TARGET_NAME} PUBLIC $<BUILD_INTERFACE:$<$<CONFIG:Asan>:-fsanitize=address>>)
        if(X_SANITIZE)
            target_compile_options(${TARGET_NAME} PRIVATE -fsanitize=${X_SANITIZE} -fno-sanitize-recover=all -fno-omit-frame-pointer)
            target_link_options(${TARGET_NAME} PUBLIC $<BUILD_INTERFACE:-fsanitize=${X_SANITIZE}>)
        endif()
    endif()
endfunction()
