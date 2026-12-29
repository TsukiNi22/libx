x_tests(app
    SOURCES
        paths/Paths.cpp
        paths/files.cpp
        text.cpp
        environment.cpp
        run.cpp
        interface.cpp
        delivery.cpp
        settings/Document.cpp
        settings/Schema.cpp
        job/Job.cpp
        job/Worker.cpp
        log/AuditLog.cpp
        log/TextLog.cpp
        cli/common.cpp
        cli/completion.cpp
        service/InstanceLock.cpp
        service/Service.cpp
        doctor/Doctor.cpp
        privilege/Privilege.cpp
        process/Command.cpp
        process/open.cpp
        process/stop.cpp
        process/list.cpp
        machine/Machine.cpp
        watch/FileWatch.cpp
        watch/LockWatch.cpp
        privilege/Secret.cpp
        system.cpp
)

# Qt applications: the header only QString adapter, tested when Qt is there
find_package(Qt6 QUIET COMPONENTS Core)
if(TARGET unit_tests_app AND Qt6Core_FOUND)
    target_sources(unit_tests_app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/settings/Qt.cpp)
    target_link_libraries(unit_tests_app PRIVATE Qt6::Core)
endif()
