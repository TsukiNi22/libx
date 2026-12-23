# x::app: the base of every program
if(WIN32)
    set(x_app_system platform/windows/command_line.cpp platform/windows/privilege.cpp platform/windows/spawn.cpp platform/windows/stop.cpp)
else()
    set(x_app_system platform/posix/system.cpp platform/posix/privilege.cpp platform/posix/spawn.cpp platform/posix/stop.cpp)
endif()

x_section(app
    SOURCES
        ## paths
        paths/Paths.cpp
        paths/files.cpp

        ## text
        text.cpp

        ## settings
        settings/Document.cpp
        settings/toml.cpp
        settings/edit.cpp

        ## job
        job/Job.cpp
        job/Worker.cpp

        ## log
        log/AuditLog.cpp
        log/TextLog.cpp

        ## cli
        cli/common.cpp
        cli/completion.cpp

        ## process
        process/Command.cpp
        process/open.cpp

        ## service
        service/InstanceLock.cpp
        service/text.cpp

        ## privilege
        privilege/Privilege.cpp

        ## doctor
        doctor/Doctor.cpp

        ## platform
        platform/${X_PLATFORM}/system.cpp
        platform/${X_PLATFORM}/Service.cpp
        platform/${X_PLATFORM}/Autostart.cpp
        ${x_app_system}
    DEPENDS utils::utils x_json Threads::Threads $<$<PLATFORM_ID:Windows>:advapi32> $<$<PLATFORM_ID:Windows>:shell32>
    FIND "Threads"
    PRIVATE_INCLUDES ${X_TOML_INCLUDE}
)

# toml++ 3.4 reaches its own TOML_UNREACHABLE on non ASCII text outside of strings (no effect once compiled)
if(X_SANITIZE AND NOT WIN32)
    set_source_files_properties(${CMAKE_CURRENT_LIST_DIR}/settings/toml.cpp ${CMAKE_CURRENT_LIST_DIR}/settings/edit.cpp
        PROPERTIES COMPILE_OPTIONS -fno-sanitize=unreachable
    )
endif()
