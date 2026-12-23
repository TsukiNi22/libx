/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Document.hpp

File Description:
##  Settings file, JSON or TOML
\**************************************************************/

#ifndef X_APP_DOCUMENT_H
    #define X_APP_DOCUMENT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "access.hpp"       // x::app::Value, find_key, make_key, erase_key, convert
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Format {
    Json,
    Toml,
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * A settings file, JSON or TOML. Keys the application doesn't know are kept. A TOML file is edited in
 * place: comments and order stay. An invalid file is never overwritten
*/
class Document {
    private:
        std::filesystem::path _file;
        x::app::Format _format = x::app::Format::Json;
        x::app::Value _values = x::app::Value::object();
        x::app::Value _saved; // content of the file, null: no file
        std::string _text; // of the file, for the TOML edition
        bool _broken = false; // invalid file: never overwritten

    public:
        // ---------- Pre-Function -------- //
        /* file */
        bool load(void); // false: no file yet. Throws Parser, then save() is refused until a load succeeds
        void save(void); // atomic, 0600. Nothing changed: the file is not written

        // ------------ Function ---------- //
        /* keys */
        template<typename T>
        _nodiscard T get(std::string_view key, T fallback) const
        {
            const x::app::Value* value = x::app::find_key(this->_values, key);

            if (value != nullptr) (void)x::app::convert(*value, fallback);
            return fallback;
        }

        _nodiscard inline std::string get(std::string_view key, const char* fallback) const {return this->get<std::string>(key, fallback);};

        template<typename T>
        void set(std::string_view key, const T& value)
        {
            x::app::make_key(this->_values, key) = value;
        }

        /* getter */
        _nodiscard inline x::app::Value& values(void)                   {return this->_values;};
        _nodiscard inline const x::app::Value& values(void) const       {return this->_values;};
        _nodiscard inline const std::filesystem::path& file(void) const {return this->_file;};
        bool erase(std::string_view key)                                {return x::app::erase_key(this->_values, key);};

        // ---------- Constructor --------- //
        explicit Document(std::filesystem::path file); // format of the extension: .toml, else JSON
        Document(std::filesystem::path file, const x::app::Format format);
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// A TOML text that is not a file (a manifest downloaded...). Throws Parser, `name` and the line in the message
_nodiscard x::app::Value parse_toml(std::string_view text, const std::string& name = "toml");

} // namespace end

#endif /* X_APP_DOCUMENT_H */
