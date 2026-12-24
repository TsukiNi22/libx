/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Secret.hpp

File Description:
##  A secret in memory that is locked, not dumped, and wiped
\**************************************************************/

#ifndef X_APP_SECRET_H
    #define X_APP_SECRET_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t, std::byte
    #include <string>           // std::string
    #include <span>             // std::span

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class SecretMode {
    Default, // what the system refuses is done without
    Strict,  // locked and left out of dumps, or no secret. Linux: not given either to a process made by fork() (never read it there)
};

//----------------------------------------------------------------//
/* CLASS */
/*
 * Its own pages: never swapped nor in a core dump when the system allows it (mlock and MADV_DONTDUMP, VirtualLock),
 * wiped before they are freed. Moved, never copied
*/
class Secret {
    private:
        std::byte* _data = nullptr;
        std::size_t _size = 0;
        std::size_t _room = 0; // bytes of the pages

    public:
        // ---------- Pre-Function -------- //
        // Copied, then `text` wiped and emptied. Throws as the constructor, `text` then left as it was
        _nodiscard static x::app::Secret take(std::string& text, const x::app::SecretMode mode = x::app::SecretMode::Default);
        void wipe(void) noexcept; // emptied

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::size_t size(void) const                 {return this->_size;};
        _nodiscard inline bool empty(void) const                       {return this->_size == 0;};
        _nodiscard inline std::span<std::byte> bytes(void)             {return {this->_data, this->_size};};
        _nodiscard inline std::span<const std::byte> bytes(void) const {return {this->_data, this->_size};};
        _nodiscard inline std::string_view view(void) const            {return {reinterpret_cast<const char*>(this->_data), this->_size};};

        // ------------ Operator ---------- //
        Secret& operator=(const Secret& other) = delete;
        Secret& operator=(Secret&& other) noexcept;

        // ---------- Constructor --------- //
        Secret(void) = default;
        // Zeros. Throws InvalidAction: no memory, or Strict and the pages are refused (over the limit of locked memory)
        explicit Secret(const std::size_t size, const x::app::SecretMode mode = x::app::SecretMode::Default);
        Secret(const Secret& other) = delete;
        Secret(Secret&& other) noexcept;

        // ----------- Destructor --------- //
        ~Secret();
};

} // namespace end

#endif /* X_APP_SECRET_H */
