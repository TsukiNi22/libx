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
##  @file FakeElevation.hpp

File Description:
##  sudo and pkexec of the tests
\**************************************************************/

#ifndef X_TESTKIT_FAKEELEVATION_H
    #define X_TESTKIT_FAKEELEVATION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Sandbox.hpp"      // x::testkit::Sandbox
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * A sudo and a pkexec that ask nothing (Unix): they note the command and run it with the rights of the
 * test, or refuse as a closed password window does. They come first in the PATH of the sandbox
*/
class FakeElevation {
    private:
        std::filesystem::path _folder;

    public:
        // ---------- Pre-Function -------- //
        void refuse(const bool refused) const;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::vector<std::string> calls(void) const; // "<tool> <arguments>" of each use

        // ---------- Constructor --------- //
        explicit FakeElevation(x::testkit::Sandbox& sandbox);
};

} // namespace end

#endif /* X_TESTKIT_FAKEELEVATION_H */
