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
##  @file watch.cpp

File Description:
##  Changes of files told by ReadDirectoryChangesW
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/watch.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>

static constexpr DWORD WATCHED = FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SIZE;
static constexpr std::size_t FOLDERS = MAXIMUM_WAIT_OBJECTS - 1; // one handle wakes
static constexpr std::size_t BUFFER_WORDS = 16384; // 64 KiB, the most a network share gives

//----------------------------------------------------------------//
/* CLASS */

// A folder read: all of it, or one file of it
struct Folder {
    HANDLE handle = INVALID_HANDLE_VALUE;
    OVERLAPPED overlapped = {};
    std::vector<DWORD> buffer = std::vector<DWORD>(BUFFER_WORDS); // aligned for its records
    std::filesystem::path path;
    std::filesystem::path file; // the only one watched, empty: all
    bool recursive = false;

    _nodiscard bool start(void)
    {
        return ::ReadDirectoryChangesW(this->handle, this->buffer.data(), static_cast<DWORD>(this->buffer.size() * sizeof(DWORD)),
            this->recursive ? TRUE : FALSE, WATCHED, nullptr, &this->overlapped, nullptr) != 0;
    }

    ~Folder()
    {
        DWORD size = 0;

        // The read under way writes in the buffer: waited for before it is freed
        if (this->handle != INVALID_HANDLE_VALUE) {
            if (::CancelIoEx(this->handle, &this->overlapped)) (void)::GetOverlappedResult(this->handle, &this->overlapped, &size, TRUE);
            (void)::CloseHandle(this->handle);
        }
        if (this->overlapped.hEvent != nullptr) (void)::CloseHandle(this->overlapped.hEvent);
    }
};

class DirectoryChanges: public x::app::platform::IWatcher {
    private:
        HANDLE _woken = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
        std::vector<std::unique_ptr<Folder>> _folders;

        // ------------ Function ---------- //
        void read(Folder& folder, std::vector<x::app::Change>& changes);

    public:
        _nodiscard std::string watch(const std::filesystem::path& path, const bool recursive) override;
        _nodiscard bool wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes) override;
        void wake(void) override;

        // ----------- Destructor --------- //
        ~DirectoryChanges() override;
};

//----------------------------------------------------------------//
/* FUNCTION */

DirectoryChanges::~DirectoryChanges()
{
    this->_folders.clear();
    if (this->_woken != nullptr) (void)::CloseHandle(this->_woken);
}

std::string DirectoryChanges::watch(const std::filesystem::path& path, const bool recursive)
{
    std::error_code failure;
    const std::filesystem::file_status status = std::filesystem::status(path, failure);
    std::unique_ptr<Folder> folder = std::make_unique<Folder>();

    if (!std::filesystem::exists(status)) return path.string() + ": no such file or folder";
    if (this->_folders.size() >= FOLDERS) return path.string() + ": too many watched";
    if (std::filesystem::is_directory(status)) {
        folder->path = path;
        folder->recursive = recursive;
    } else {
        folder->path = path.has_parent_path() ? path.parent_path() : std::filesystem::path(".");
        folder->file = path;
    }
    folder->handle = ::CreateFileW(folder->path.c_str(), FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
    folder->overlapped.hEvent = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (folder->handle == INVALID_HANDLE_VALUE || folder->overlapped.hEvent == nullptr || !folder->start())
        return path.string() + ": error " + std::to_string(::GetLastError());
    this->_folders.push_back(std::move(folder));
    return "";
}

void DirectoryChanges::read(Folder& folder, std::vector<x::app::Change>& changes)
{
    const char* at = reinterpret_cast<const char*>(folder.buffer.data());
    DWORD size = 0;
    const bool read = ::GetOverlappedResult(folder.handle, &folder.overlapped, &size, FALSE) != 0;

    if (read && size == 0) // more than the buffer holds
        changes.push_back({.path = folder.file.empty() ? folder.path : folder.file, .kind = x::app::ChangeKind::Rescan});
    while (read && size > 0) {
        const FILE_NOTIFY_INFORMATION* record = reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(at);
        const std::wstring name(record->FileName, record->FileNameLength / sizeof(wchar_t));
        const bool appeared = record->Action == FILE_ACTION_ADDED || record->Action == FILE_ACTION_RENAMED_NEW_NAME;
        const bool left = record->Action == FILE_ACTION_REMOVED || record->Action == FILE_ACTION_RENAMED_OLD_NAME;
        const std::filesystem::path path = folder.file.empty() ? folder.path / name : folder.file;
        std::error_code failure;

        // A file alone: the others are left out, the names have no case. A folder written to is what it holds
        if ((folder.file.empty() || ::CompareStringOrdinal(folder.file.filename().c_str(), -1, name.c_str(), -1, TRUE) == CSTR_EQUAL)
                && (appeared || left || !std::filesystem::is_directory(path, failure)))
            changes.push_back({.path = path, .kind = appeared ? x::app::ChangeKind::Created
                : (left ? x::app::ChangeKind::Removed : x::app::ChangeKind::Modified)});
        if (record->NextEntryOffset == 0) break;
        at += record->NextEntryOffset;
    }
    (void)::ResetEvent(folder.overlapped.hEvent);
    if (!read || !folder.start()) // the folder is gone, its event stays reset
        changes.push_back({.path = folder.file.empty() ? folder.path : folder.file, .kind = x::app::ChangeKind::Removed});
}

bool DirectoryChanges::wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes)
{
    std::vector<HANDLE> handles = {this->_woken};

    for (const std::unique_ptr<Folder>& folder: this->_folders)
        handles.push_back(folder->overlapped.hEvent);

    const DWORD ready = ::WaitForMultipleObjects(static_cast<DWORD>(handles.size()), handles.data(), FALSE,
        timeout.count() < 0 ? INFINITE : static_cast<DWORD>(timeout.count()));
    if (ready == WAIT_OBJECT_0 || ready == WAIT_FAILED) return false;
    if (ready > WAIT_OBJECT_0 && ready < WAIT_OBJECT_0 + handles.size()) this->read(*this->_folders[ready - WAIT_OBJECT_0 - 1], changes);
    return true;
}

void DirectoryChanges::wake(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    (void)::SetEvent(this->_woken);
}

std::unique_ptr<x::app::platform::IWatcher> x::app::platform::make_watcher(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::make_unique<DirectoryChanges>();
}
