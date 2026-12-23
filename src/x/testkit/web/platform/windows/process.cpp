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
##  @file process.cpp

File Description:
##  Firefox in a job: closing it ends every process of the browser
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/process.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Quoted so that the C runtime of the program reads it back as one argument
static std::wstring quoted(const std::wstring& argument)
{
    std::wstring out = L"\"";
    std::size_t backslashes = 0;

    for (const wchar_t c: argument) {
        if (c == L'"') out.append(backslashes + 1, L'\\');
        backslashes = c == L'\\' ? backslashes + 1 : 0;
        out += c;
    }
    out.append(backslashes, L'\\');
    return out + L'"';
}

x::testkit::ChildProcess::ChildProcess(const std::filesystem::path& program, const std::vector<std::string>& arguments)
{
    std::wstring line = quoted(program.wstring());
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    STARTUPINFOW startup{};
    PROCESS_INFORMATION started{};
    const HANDLE job = ::CreateJobObjectW(nullptr, nullptr);

    for (const std::string& argument: arguments)
        line += L' ' + quoted(std::filesystem::path(std::u8string(argument.begin(), argument.end())).wstring());
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    startup.cb = sizeof(startup);

    // Suspended until it is in the job: its children are then in it too
    if (job == nullptr || !::SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))
        || !::CreateProcessW(program.wstring().c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED | CREATE_NO_WINDOW,
            nullptr, nullptr, &startup, &started)) {
        if (job != nullptr) (void)::CloseHandle(job);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "Browser: can not start: " + program.string());
    }
    (void)::AssignProcessToJobObject(job, started.hProcess);
    (void)::ResumeThread(started.hThread);
    (void)::CloseHandle(started.hThread);
    this->_handle = reinterpret_cast<std::intptr_t>(job);
    this->_program = reinterpret_cast<std::intptr_t>(started.hProcess);
}

bool x::testkit::ChildProcess::running(void) // xstyle: ignore CPP-SINGLE-STATEMENT (needs windows.h)
{
    return ::WaitForSingleObject(reinterpret_cast<HANDLE>(this->_program), 0) == WAIT_TIMEOUT;
}

x::testkit::ChildProcess::~ChildProcess()
{
    (void)::CloseHandle(reinterpret_cast<HANDLE>(this->_handle));
    // The profile is removed once its files are released
    (void)::WaitForSingleObject(reinterpret_cast<HANDLE>(this->_program), 5000);
    (void)::CloseHandle(reinterpret_cast<HANDLE>(this->_program));
}
