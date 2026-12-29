# x::web: files of a web interface, embedded or served from a folder, with the theme and components of web/
find_program(X_PYTHON NAMES python3 python)
if(NOT X_PYTHON)
    x_section_missing(web "python3")
    return()
endif()

x_section(web
    SOURCES
        assets/Assets.cpp
        assets/serve.cpp
    DEPENDS x::app x::design x::net utils::utils
    REQUIRES_RPM python3 # x_web_pack() of the applications
    REQUIRES_DEB python3
    REQUIRES_ARCH python
)

# web/ and the tokens of design/ joined into /x.css and /x.js, embedded in the section
if(TARGET x_web)
    set(x_web_folder ${CMAKE_SOURCE_DIR}/web)
    set(x_web_css
        ${X_DESIGN_CSS}
        ${x_web_folder}/theme/base.css
        ${x_web_folder}/theme/layout.css
        ${x_web_folder}/theme/components.css
    )
    # The order is the one of their dependencies
    set(x_web_js ${X_DESIGN_JS})
    foreach(name core i18n theme keyboard overlay controls table form pairing page delivery)
        list(APPEND x_web_js ${x_web_folder}/components/${name}.js)
    endforeach()

    set(x_web_library ${CMAKE_BINARY_DIR}/web/library_pack.cpp)
    add_custom_command(
        OUTPUT ${x_web_library}
        COMMAND ${X_PYTHON} -I ${x_web_folder}/pack/embed.py
            --bundle /x.css ${x_web_css}
            --bundle /x.js ${x_web_js}
            --cpp ${x_web_library} --namespace x::web --name library_pack
            --export ${CMAKE_BINARY_DIR}/web/x
        DEPENDS ${x_web_folder}/pack/embed.py ${x_web_css} ${x_web_js}
        COMMENT "Pack the web theme and components of libx"
        VERBATIM
    )
    target_sources(x_web PRIVATE ${x_web_library})

    include(${x_web_folder}/pack/XWebPack.cmake)
    # x_web_pack and embed.py for the applications, /x.css and /x.js for the documentation
    x_data(web web/pack web/pack)
    if(NOT LIBX_PACKAGE)
        include(GNUInstallDirs)
        install(FILES ${CMAKE_BINARY_DIR}/web/x/x.css ${CMAKE_BINARY_DIR}/web/x/x.js
            DESTINATION ${CMAKE_INSTALL_DATADIR}/libx/web/x COMPONENT headers
        )
    endif()
endif()
