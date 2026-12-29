# The completion tables of tables/ put in the library: <output> holds x::term::completion_tables()
function(x_completion_tables OUTPUT)
    file(GLOB files CONFIGURE_DEPENDS ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tables/*.txt)
    list(SORT files)
    if(NOT WIN32)
        list(FILTER files EXCLUDE REGEX "/windows\\.txt$") # names Unix has for other programs
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${files})

    set(body "// Written by CMake from src/x/term/complete/tables/\n#include \"x/term/complete/tables.hpp\"\n\n")
    string(APPEND body "std::vector<std::string_view> x::term::completion_tables(void)\n{\n    return {\n")
    foreach(table ${files})
        file(READ ${table} text)
        string(APPEND body "        R\"XTABLE(${text})XTABLE\",\n")
    endforeach()
    string(APPEND body "    };\n}\n")
    # @ONLY with a single variable: the text of the tables is not read as CMake
    file(CONFIGURE OUTPUT ${OUTPUT} CONTENT "@body@" @ONLY)
endfunction()
