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
##  @file fuzz.hpp

File Description:
##  Reproducible mutations of inputs for the parsers
\**************************************************************/

#ifndef X_TESTKIT_FUZZ_H
    #define X_TESTKIT_FUZZ_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <cstdint>          // std::uint64_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Random edits of an input, the same for a same seed on every system
_nodiscard std::string mutate(std::string_view input, const std::uint64_t seed);

// Mutation fuzzing of a parser: `target` gets `iterations` mutated seeds, the same at every run
// The target catches the errors it expects; another one stops and is thrown with the input
void fuzz(const std::vector<std::string>& seeds, const std::size_t iterations,
    const std::function<void(const std::string&)>& target, const std::uint64_t seed = 1);

} // namespace end

#endif /* X_TESTKIT_FUZZ_H */
