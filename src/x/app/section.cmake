# x::app: the base of every program
x_section(app
    SOURCES
        ## paths
        paths/Paths.cpp
        paths/files.cpp

        ## settings
        settings/Document.cpp
        settings/toml.cpp
        settings/edit.cpp

        ## job
        job/Job.cpp

        ## log
        log/AuditLog.cpp
        log/TextLog.cpp

        ## cli
        cli/common.cpp
        cli/completion.cpp

        ## service
        service/InstanceLock.cpp
        service/text.cpp

        ## doctor
        doctor/Doctor.cpp

        ## platform
        platform/${X_PLATFORM}/system.cpp
        platform/${X_PLATFORM}/Service.cpp
        platform/${X_PLATFORM}/Autostart.cpp
    DEPENDS utils::utils x_json Threads::Threads $<$<PLATFORM_ID:Windows>:advapi32>
    FIND "Threads"
    PRIVATE_INCLUDES ${X_TOML_INCLUDE}
)

# toml++ 3.4 reaches its own TOML_UNREACHABLE on non ASCII text outside of strings (no effect once compiled)
if(X_SANITIZE AND NOT WIN32)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/settings/toml.cpp ${CMAKE_CURRENT_LIST_DIR}/settings/edit.cpp
        PROPERTIES COMPILE_OPTIONS -fno-sanitize=unreachable
    )
endif()
