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
##  @file InstanceLock.hpp

File Description:
##  Lock of the single instance of a program
\**************************************************************/

#ifndef X_APP_INSTANCELOCK_H
    #define X_APP_INSTANCELOCK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <cstdint>          // std::intptr_t

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * One instance of an application: a lock held on a file, released when the process ends, however it ends
 * Same file and content as QLockFile: an older Qt build of the application sees it
*/
class InstanceLock {
    private:
        std::filesystem::path _file;
        std::intptr_t _handle = -1; // -1: not held

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool tryLock(void); // false: another instance holds it
        void unlock(void);
        _nodiscard std::optional<long long> owner(void) const; // process id written in the file

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool locked(void) const {return this->_handle != -1;};

        // ---------- Constructor --------- //
        explicit InstanceLock(std::filesystem::path file);
        InstanceLock(const x::app::InstanceLock&) = delete;
        x::app::InstanceLock& operator=(const x::app::InstanceLock&) = delete;

        // ----------- Destructor --------- //
        ~InstanceLock();
};

} // namespace end

#endif /* X_APP_INSTANCELOCK_H */
