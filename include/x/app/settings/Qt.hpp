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
##  @file Qt.hpp

File Description:
##  QString in the settings
\**************************************************************/

#ifndef X_APP_QT_H
    #define X_APP_QT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include <nlohmann/json.hpp>    // nlohmann::json, nlohmann::adl_serializer
    #include <QString>              // QString
    #include <string>               // std::string

// Qt applications: QString fields in x::app::Schema and Document (header only, libx doesn't link Qt)
namespace nlohmann { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
template<>
struct adl_serializer<QString> {
    static void to_json(nlohmann::json& into, const QString& value)   {into = value.toStdString();};
    static void from_json(const nlohmann::json& from, QString& value) {value = QString::fromStdString(from.get<std::string>());};
};

} // namespace end

#endif /* X_APP_QT_H */
