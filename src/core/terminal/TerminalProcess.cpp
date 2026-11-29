#include "TerminalProcess.h"
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <strsafe.h>
#endif

namespace vrutti::core::terminal {

    namespace {

        // The folder the shell starts in when no folder is opened.
        //
        // The editor sets its own folder to the place of the program, so
        // that the paths of the program work. The shell of the user must
        // not start there: the user would be in the inside of the editor
        // and would see the sources of the editor instead of their own
        // work. It starts in the root of the drive of the system.
        std::wstring defaultShellFolder() {
#ifdef _WIN32
            // The drive of the system is told by the environment.
            const char* drive = std::getenv("SystemDrive");
            if (drive && *drive) {
                std::wstring out;
                for (const char* p = drive; *p; ++p) {
                    out += static_cast<wchar_t>(*p);
                }
                if (!out.empty() && out.back() != L'\\') out += L'\\';
                return out;
            }

            // The folder of windows is on the drive of the system.
            wchar_t windows[MAX_PATH] = { 0 };
            if (GetWindowsDirectoryW(windows, MAX_PATH)) {
                std::wstring out(windows);
                const size_t slash = out.find(L'\\');
                if (slash != std::wstring::npos) out = out.substr(0, slash + 1);
                return out;
            }
#endif
            return std::wstring();
        }

    } // namespace

    TerminalProcess::TerminalProcess() {
    }

    TerminalProcess::~TerminalProcess() {
        stop();
    }

    bool TerminalProcess::start(const std::string& cwd,
                                OutputCallback callback,
                                std::string& error) {
        if (m_running) return false;
        m_outputCallback = callback;
        error.clear();

#ifdef _WIN32
        // The shell is given pipes of its own.
        //
        // The shell of windows is a program of the console: it writes with
        // the calls of the console and it reads the keys with them. When it
        // is given a console that lives in a pipe -- the console of windows
        // that the editor makes with `CreatePseudoConsole` -- the words of
        // the shell and the words of that console fight over the same
        // pipes: the keys of the user are echoed by the console and never
        // reach the shell, so the command is written on the screen and is
        // never run.
        //
        // With plain pipes the shell reads the keys as they come and writes
        // its words as it has them: a real shell, that runs the commands of
        // the user. The colours of the console are the price of that, and
        // they are the next thing the editor has to win.
        SECURITY_ATTRIBUTES saAttr;
        saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
        saAttr.bInheritHandle = TRUE;
        saAttr.lpSecurityDescriptor = NULL;

        HANDLE hInRd = NULL, hInWr = NULL, hOutRd = NULL, hOutWr = NULL;
        if (!CreatePipe(&hInRd, &hInWr, &saAttr, 0) ||
            !CreatePipe(&hOutRd, &hOutWr, &saAttr, 0)) {
            error = "the pipes of the shell could not be made";
            if (hInRd) CloseHandle(hInRd);
            if (hInWr) CloseHandle(hInWr);
            if (hOutRd) CloseHandle(hOutRd);
            if (hOutWr) CloseHandle(hOutWr);
            return false;
        }

        STARTUPINFOW si;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdInput = hInRd;
        si.hStdOutput = hOutWr;
        si.hStdError = hOutWr;

        // The room of the command has to hold the whole path of the shell:
        // windows writes that path into the room of the command.
        wchar_t cmd[512];
        _snwprintf_s(cmd, sizeof(cmd) / sizeof(cmd[0]), _TRUNCATE,
                     L"powershell.exe -NoLogo");

        // The folder of the workspace. A folder that is not there is not
        // given: the shell then starts in the root of the drive of the
        // system.
        LPCWSTR pCwd = NULL;
        std::wstring wCwd;
        std::string folder = cwd;
        if (!folder.empty()) {
            std::error_code ec;
            std::filesystem::path path(folder);
            if (!std::filesystem::is_directory(path, ec) || ec) folder.clear();
        }
        if (folder.empty()) {
            wCwd = defaultShellFolder();
        } else {
            int size_needed = MultiByteToWideChar(CP_UTF8, 0, folder.data(), (int)folder.size(), NULL, 0);
            wCwd.resize(size_needed, 0);
            MultiByteToWideChar(CP_UTF8, 0, folder.data(), (int)folder.size(), &wCwd[0], size_needed);
        }
        if (!wCwd.empty()) pCwd = wCwd.c_str();

        PROCESS_INFORMATION piProcInfo;
        ZeroMemory(&piProcInfo, sizeof(piProcInfo));

        // The shell has to inherit the ends of the pipes: they are its own
        // words.
        BOOL bSuccess = CreateProcessW(NULL, cmd, NULL, NULL, TRUE,
                                       CREATE_UNICODE_ENVIRONMENT, NULL, pCwd,
                                       &si, &piProcInfo);
        if (!bSuccess) {
            error = "the shell of the editor could not be started";
            CloseHandle(hInRd);
            CloseHandle(hInWr);
            CloseHandle(hOutRd);
            CloseHandle(hOutWr);
            return false;
        }

        // The ends of the pipes that the editor keeps are now held in the
        // members of the class: they stay open as long as the shell lives.
        m_hIn_Rd = hInRd;
        m_hIn_Wr = hInWr;
        m_hOut_Rd = hOutRd;
        m_hOut_Wr = hOutWr;

        m_hProcess = piProcInfo.hProcess;
        CloseHandle(piProcInfo.hThread);

        // Assign to Job Object to ensure child processes are killed when IDE exits or crashes
        m_hJob = CreateJobObject(NULL, NULL);
        if (m_hJob) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli = { 0 };
            jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            SetInformationJobObject(m_hJob, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
            AssignProcessToJobObject(m_hJob, m_hProcess);
        }

        m_running = true;
        m_readThread = std::thread(&TerminalProcess::readLoop, this);
        m_writeThread = std::thread(&TerminalProcess::writeLoop, this);
        return true;
#else
        error = "this system has no terminal of the editor yet";
        return false;
#endif
    }

    void TerminalProcess::stop() {
        if (!m_running) return;
        m_running = false;

        // Wake the writer up.
        m_writeSignal.notify_all();

#ifdef _WIN32
        // The shell is taken away with everything it started.
        if (m_hProcess) {
            TerminateProcess(m_hProcess, 0);
            CloseHandle(m_hProcess);
            m_hProcess = NULL;
        }

        if (m_hJob) {
            CloseHandle(m_hJob);
            m_hJob = NULL;
        }
#endif

        // The pipes are closed, so that the reader and the writer do not
        // wait for ever.
#ifdef _WIN32
        if (m_hIn_Wr) {
            CloseHandle(m_hIn_Wr);
            m_hIn_Wr = NULL;
        }
        if (m_hOut_Rd) {
            CloseHandle(m_hOut_Rd);
            m_hOut_Rd = NULL;
        }
        if (m_hIn_Rd) {
            CloseHandle(m_hIn_Rd);
            m_hIn_Rd = NULL;
        }
        if (m_hOut_Wr) {
            CloseHandle(m_hOut_Wr);
            m_hOut_Wr = NULL;
        }
#endif

        if (m_writeThread.joinable()) {
            m_writeThread.join();
        }
        if (m_readThread.joinable()) {
            m_readThread.join();
        }
    }

    void TerminalProcess::writeInput(const std::string& input) {
        if (!m_running || input.empty()) return;
        const std::string text = withEnterAsLineEnd(input);
        {
            std::lock_guard<std::mutex> lock(m_writeMutex);
            m_writeQueue.push_back(text);
        }
        m_writeSignal.notify_one();
    }

    // The end of a line, the way a shell on the web wants it.
    //
    // The page sends the enter key as a carriage return, the way a
    // terminal on the web does it. A shell that reads a stream of words
    // ends a line with a line feed: a carriage return on its own is a key
    // that moves the cursor to the first place of the line, and the shell
    // waits for ever for the end of the command.
    std::string TerminalProcess::withEnterAsLineEnd(const std::string& input) {
        std::string out;
        out.reserve(input.size());
        for (size_t i = 0; i < input.size(); ++i) {
            if (input[i] == '\r') {
                // A carriage return that is already followed by a line feed
                // is left alone.
                if (i + 1 < input.size() && input[i + 1] == '\n') {
                    out += '\r';
                    continue;
                }
                out += '\n';
                continue;
            }
            out += input[i];
        }
        return out;
    }

    void TerminalProcess::resize(int cols, int rows) {
        // The shell is given plain pipes, so it has no screen of its own to
        // resize: the page draws the terminal as it is, and the shell
        // writes its words as they come.
        m_cols = cols;
        m_rows = rows;
    }

    // Reads the words of the shell.
    //
    // The words come from the pipe of the shell: the shell writes into it,
    // and the editor reads what comes out.
    void TerminalProcess::readLoop() {
#ifdef _WIN32
        while (m_running) {
            HANDLE handle = m_hOut_Rd;
            if (!handle) break;

            // The wait is short, so that the reader notices that the
            // terminal was closed.
            WaitForSingleObject(handle, 100);

            DWORD available = 0;
            if (!PeekNamedPipe(handle, nullptr, 0, nullptr, &available, nullptr)) {
                // The pipe is closed: the shell is gone.
                m_hOut_Rd = nullptr;
                continue;
            }
            if (available == 0) continue;
            if (available > 65536) available = 65536;

            std::string buffer;
            buffer.resize(available);
            DWORD read = 0;
            if (!ReadFile(handle, buffer.data(), available, &read, nullptr)) {
                continue;
            }
            buffer.resize(read);
            if (!buffer.empty() && m_outputCallback) {
                m_outputCallback(buffer);
            }
        }
#endif
    }

    // Sends the keys of the user to the shell.
    //
    // The keys are sent on a thread of their own: a shell that does not
    // read them must not hold the editor.
    void TerminalProcess::writeLoop() {
#ifdef _WIN32
        while (m_running) {
            std::string text;
            {
                std::unique_lock<std::mutex> lock(m_writeMutex);
                if (m_writeQueue.empty()) {
                    m_writeSignal.wait_for(lock, std::chrono::milliseconds(100));
                    continue;
                }
                text = m_writeQueue.front();
                m_writeQueue.pop_front();
            }

            DWORD written = 0;
            if (m_hIn_Wr) {
                WriteFile(m_hIn_Wr, text.data(), (DWORD)text.size(), &written, nullptr);
            }
        }
#endif
    }

} // namespace vrutti::core::terminal
