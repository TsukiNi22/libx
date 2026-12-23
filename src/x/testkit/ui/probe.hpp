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
##  @file probe.hpp

File Description:
##  What a user reads of a widget
\**************************************************************/

#ifndef X_TESTKIT_PROBE_H
    #define X_TESTKIT_PROBE_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <QWidget>          // QWidget
    #include <string>           // std::string

namespace x::testkit::probe { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string text_of(const QWidget& widget); // shown by it, "" when it shows none
_nodiscard std::string name_of(const QWidget& widget); // objectName, else accessible name, text, class

} // namespace end

#endif /* X_TESTKIT_PROBE_H */
