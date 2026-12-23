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
##  @file text.hpp

File Description:
##  Text of a CoreFoundation string
\**************************************************************/

#ifndef TEXT_H
    #define TEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include <CoreFoundation/CoreFoundation.h>  // CFStringRef, CFStringGetCString
    #include <string>                           // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard inline std::string from_cf(const CFStringRef value)
{
    if (value == nullptr) return "";

    const CFIndex size = ::CFStringGetMaximumSizeForEncoding(::CFStringGetLength(value), kCFStringEncodingUTF8) + 1;
    std::string text(static_cast<std::size_t>(size), '\0');

    if (!::CFStringGetCString(value, text.data(), size, kCFStringEncodingUTF8)) return "";
    text.resize(text.find('\0'));
    return text;
}

} // namespace end

#endif /* TEXT_H */
