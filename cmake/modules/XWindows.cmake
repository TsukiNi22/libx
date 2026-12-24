#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  XWindows.cmake
#
#File Description:
#**  x_windows_resources(<target> ICON <file.ico> DESCRIPTION <text> [NAME <product>] [VERSION <x.y.z>]
#**                      [COMPANY <text>] [COPYRIGHT <text>] [MANIFEST <file>])
#**  Icon, manifest (UTF-8 code page, long paths, no elevation, Windows 10) and version resource of a Windows
#**  program or DLL, nothing outside Windows. It needs no libx library: include it from the CMakeLists.txt
#**  NAME: OUTPUT_NAME of the target (set it before), VERSION: the one of project()
#**************************************************************#

include_guard(GLOBAL)

# The resource compiler cannot be enabled from a function
if(WIN32)
    enable_language(RC)
endif()

# Text of a string of a .rc file
function(_x_windows_rc_text variable value)
    string(REPLACE "\\" "\\\\" value "${value}")
    string(REPLACE "\"" "\"\"" value "${value}")
    set(${variable} "${value}" PARENT_SCOPE)
endfunction()

function(x_windows_resources target)
    if(NOT WIN32)
        return()
    endif()
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "ICON;DESCRIPTION;NAME;VERSION;COMPANY;COPYRIGHT;MANIFEST" "")
    if(DEFINED ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "x_windows_resources: unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    foreach(option ICON DESCRIPTION)
        if(NOT DEFINED ARG_${option})
            message(FATAL_ERROR "x_windows_resources: ${option} is required")
        endif()
    endforeach()
    get_filename_component(icon "${ARG_ICON}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT EXISTS "${icon}")
        message(FATAL_ERROR "x_windows_resources: no such icon: ${icon}")
    endif()

    get_target_property(type ${target} TYPE)
    if(type STREQUAL "EXECUTABLE")
        set(file_type 1) # VFT_APP
        set(manifest_id 1)
        set(suffix ".exe")
    elseif(type STREQUAL "SHARED_LIBRARY" OR type STREQUAL "MODULE_LIBRARY")
        set(file_type 2) # VFT_DLL
        set(manifest_id 2)
        set(suffix ".dll")
    else()
        message(FATAL_ERROR "x_windows_resources: ${target} is neither a program nor a DLL")
    endif()

    get_target_property(output ${target} OUTPUT_NAME)
    if(NOT output)
        set(output ${target})
    endif()
    if(NOT DEFINED ARG_NAME)
        set(ARG_NAME "${output}")
    endif()
    if(NOT DEFINED ARG_VERSION)
        set(ARG_VERSION "${PROJECT_VERSION}")
    endif()
    if(ARG_VERSION STREQUAL "")
        set(ARG_VERSION "0.0.0")
    endif()
    if(NOT DEFINED ARG_COMPANY)
        set(ARG_COMPANY "TsukiNi22")
    endif()
    if(NOT DEFINED ARG_COPYRIGHT)
        set(ARG_COPYRIGHT "${ARG_COMPANY}")
    endif()

    # FILEVERSION takes four numbers
    string(REGEX MATCHALL "[0-9]+" numbers "${ARG_VERSION}")
    list(APPEND numbers 0 0 0 0)
    list(SUBLIST numbers 0 4 numbers)
    list(JOIN numbers "," numbers)

    set(folder "${CMAKE_CURRENT_BINARY_DIR}/x_windows/${target}")
    set(resource "${folder}/${target}.rc")
    if(DEFINED ARG_MANIFEST)
        get_filename_component(manifest "${ARG_MANIFEST}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    else()
        set(manifest "${folder}/${target}.manifest")
        set(content [=[<?xml version="1.0" encoding="UTF-8" standalone="yes"?>
<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3">
    <security>
      <requestedPrivileges>
        <requestedExecutionLevel level="asInvoker" uiAccess="false"/>
      </requestedPrivileges>
    </security>
  </trustInfo>
  <compatibility xmlns="urn:schemas-microsoft-com:compatibility.v1">
    <application>
      <supportedOS Id="{8e0f7a12-bfb3-4fe8-b9a5-48fd50a15a9a}"/>
    </application>
  </compatibility>
  <application xmlns="urn:schemas-microsoft-com:asm.v3">
    <windowsSettings>
      <activeCodePage xmlns="http://schemas.microsoft.com/SMI/2019/WindowsSettings">UTF-8</activeCodePage>
      <longPathAware xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">true</longPathAware>
      <dpiAware xmlns="http://schemas.microsoft.com/SMI/2005/WindowsSettings">true/pm</dpiAware>
      <dpiAwareness xmlns="http://schemas.microsoft.com/SMI/2016/WindowsSettings">PerMonitorV2</dpiAwareness>
    </windowsSettings>
  </application>
</assembly>
]=])
        file(CONFIGURE OUTPUT "${manifest}" CONTENT "@content@" @ONLY)
    endif()

    _x_windows_rc_text(icon_text "${icon}")
    _x_windows_rc_text(manifest_text "${manifest}")
    _x_windows_rc_text(name_text "${ARG_NAME}")
    _x_windows_rc_text(file_text "${output}${suffix}")
    _x_windows_rc_text(description_text "${ARG_DESCRIPTION}")
    _x_windows_rc_text(company_text "${ARG_COMPANY}")
    _x_windows_rc_text(copyright_text "${ARG_COPYRIGHT}")

    # Numbers in place of the names of <winver.h>: the file needs no header
    string(CONCAT content
        "#pragma code_page(65001)\n"
        "IDI_ICON1 ICON \"${icon_text}\"\n"
        "${manifest_id} 24 \"${manifest_text}\"\n"
        "\n"
        "1 VERSIONINFO\n"
        "FILEVERSION ${numbers}\n"
        "PRODUCTVERSION ${numbers}\n"
        "FILEFLAGSMASK 0x3fL\n"
        "FILEFLAGS 0x0L\n"
        "FILEOS 0x40004L\n"
        "FILETYPE ${file_type}\n"
        "FILESUBTYPE 0x0L\n"
        "BEGIN\n"
        "    BLOCK \"StringFileInfo\"\n"
        "    BEGIN\n"
        "        BLOCK \"040904b0\"\n"
        "        BEGIN\n"
        "            VALUE \"CompanyName\", \"${company_text}\"\n"
        "            VALUE \"FileDescription\", \"${description_text}\"\n"
        "            VALUE \"FileVersion\", \"${ARG_VERSION}\"\n"
        "            VALUE \"InternalName\", \"${name_text}\"\n"
        "            VALUE \"LegalCopyright\", \"${copyright_text}\"\n"
        "            VALUE \"OriginalFilename\", \"${file_text}\"\n"
        "            VALUE \"ProductName\", \"${name_text}\"\n"
        "            VALUE \"ProductVersion\", \"${ARG_VERSION}\"\n"
        "        END\n"
        "    END\n"
        "    BLOCK \"VarFileInfo\"\n"
        "    BEGIN\n"
        "        VALUE \"Translation\", 0x409, 1200\n"
        "    END\n"
        "END\n"
    )
    file(CONFIGURE OUTPUT "${resource}" CONTENT "@content@" @ONLY)

    set_source_files_properties("${resource}" TARGET_DIRECTORY ${target}
        PROPERTIES OBJECT_DEPENDS "${icon};${manifest}")
    target_sources(${target} PRIVATE "${resource}")
endfunction()
