#include "TerminalProcess.h"
#include <chrono>
#include <thread>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#include <strsafe.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <pty.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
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
#else
            // Everywhere else the root of the disk is the place where the
            // shell starts when no folder is open.
            return L"/";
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
        // The shell is given a console of its own when windows can make one.
        //
        // The console is what makes the shell a shell of the user: it
        // writes its colours, it moves its cursor, and the programs that
        // want the whole screen have it. When the console cannot be made,
        // the shell is given plain pipes: it is still a real shell that
        // runs the commands, but it has no colours.
        if (!startWithConsole(cwd, error)) {
            const std::string consoleError = error;
            error.clear();
            if (!startWithPipes(cwd, error)) {
                // The reason of the console is more telling than the reason
                // of the pipes, when both failed.
                if (!consoleError.empty()) error = consoleError;
                return false;
            }
        }
#else
        // The shell is given a console of its own.
        //
        // A pair of ends of a terminal is made, the shell is given the one
        // end and the editor keeps the other one. The shell then believes
        // that it is in a terminal of the user: it writes its prompt, it
        // writes its colours and it asks its questions the way it always
        // does.
        int master = -1;
        int slave = -1;
        struct winsize size;
        size.ws_col = static_cast<unsigned short>(m_cols);
        size.ws_row = static_cast<unsigned short>(m_rows);
        size.ws_xpixel = 0;
        size.ws_ypixel = 0;
        if (openpty(&master, &slave, nullptr, nullptr, &size) != 0) {
            error = "the console of the shell could not be made";
            return false;
        }

        // The folder of the workspace. A folder that is not there is not
        // given: the shell then starts in the root of the disk.
        std::string folder = cwd;
        if (!folder.empty()) {
            std::error_code ec;
            std::filesystem::path path(folder);
            if (!std::filesystem::is_directory(path, ec) || ec) folder.clear();
        }
        if (folder.empty()) {
            // The root of the disk: the shell of the user must not start
            // in the inside of the editor.
            folder = "/";
        }

        // The shell of the user: the one of the environment, or the one of
        // the system.
        std::string shell = "/bin/sh";
        if (const char* fromEnvironment = std::getenv("SHELL")) {
            if (*fromEnvironment) shell = fromEnvironment;
        }

        const pid_t pid = fork();
        if (pid < 0) {
            error = "the shell of the editor could not be started";
            close(master);
            close(slave);
            return false;
        }

        if (pid == 0) {
            // The child: the shell is started without a shell of its own.
            //
            // The console of the shell is the end that was made for it, and
            // the shell is the head of a group of its own, so that the
            // programs it starts go away with it.
            setsid();
            ioctl(slave, TIOCSCTTY, 0);
            dup2(slave, STDIN_FILENO);
            dup2(slave, STDOUT_FILENO);
            dup2(slave, STDERR_FILENO);
            if (slave > STDERR_FILENO) close(slave);
            close(master);

            if (!folder.empty()) {
                if (chdir(folder.c_str()) != 0) {
                    // A folder that is not there is not a reason to stop:
                    // the shell starts in the place of the editor.
                }
            }
            setenv("TERM", "xterm-256color", 1);

            const char* argv[] = {shell.c_str(), nullptr};
            execv(shell.c_str(), const_cast<char* const*>(argv));
            _exit(127);
        }

        // The editor keeps the master end: the keys go into it and the words
        // of the shell come out of it.
        close(slave);
        m_master = master;
        m_pid = pid;
#endif

        m_running = true;
        m_readThread = std::thread(&TerminalProcess::readLoop, this);
        m_writeThread = std::thread(&TerminalProcess::writeLoop, this);
        return true;
    }

#ifdef _WIN32

    // The folder the shell starts in, as windows wants it.
    //
    // A folder that is not there is not given: the shell then starts in
    // the root of the drive of the system.
    static std::wstring shellFolderOf(const std::string& cwd) {
        std::string folder = cwd;
        if (!folder.empty()) {
            std::error_code ec;
            std::filesystem::path path(folder);
            if (!std::filesystem::is_directory(path, ec) || ec) folder.clear();
        }
        if (folder.empty()) return defaultShellFolder();

        int size_needed = MultiByteToWideChar(CP_UTF8, 0, folder.data(),
                                               (int)folder.size(), NULL, 0);
        if (size_needed <= 0) return std::wstring();
        std::wstring wide;
        wide.resize(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, folder.data(), (int)folder.size(),
                            &wide[0], size_needed);
        return wide;
    }

    // The shell of the user on windows.
    //
    // The shell of powershell is the one of the system. It is the shell of
    // the user, so it writes its colours and its prompt the way the user
    // expects them.
    static std::wstring shellCommandOf() {
        return L"powershell.exe -NoLogo";
    }

    // Starts the shell with a console of its own.
    //
    // The console of windows that lives in a pipe is made, the shell is
    // given it, and the editor keeps the two ends of the pipes that join
    // them: the one it writes the keys of the user into, and the one it
    // reads the words of the shell out of.
    bool TerminalProcess::startWithConsole(const std::string& cwd, std::string& error) {
        // The pipes that join the console and the editor.
        SECURITY_ATTRIBUTES saAttr;
        saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
        saAttr.bInheritHandle = TRUE;
        saAttr.lpSecurityDescriptor = NULL;

        HANDLE inputRead = NULL, inputWrite = NULL, outputRead = NULL, outputWrite = NULL;
        if (!CreatePipe(&inputRead, &inputWrite, &saAttr, 0) ||
            !CreatePipe(&outputRead, &outputWrite, &saAttr, 0)) {
            error = "the pipes of the console could not be made";
            if (inputRead) CloseHandle(inputRead);
            if (inputWrite) CloseHandle(inputWrite);
            if (outputRead) CloseHandle(outputRead);
            if (outputWrite) CloseHandle(outputWrite);
            return false;
        }

        // The console itself.
        COORD size;
        size.X = static_cast<SHORT>(m_cols > 0 ? m_cols : 80);
        size.Y = static_cast<SHORT>(m_rows > 0 ? m_rows : 30);

        HPCON console = nullptr;
        const HRESULT made = CreatePseudoConsole(size, inputRead, outputWrite, 0, &console);
        if (FAILED(made) || !console) {
            error = "the console of the shell could not be made";
            CloseHandle(inputRead);
            CloseHandle(inputWrite);
            CloseHandle(outputRead);
            CloseHandle(outputWrite);
            return false;
        }

        // The console holds the ends of the pipes that it needs. The ends
        // that the editor keeps are the other two.
        //
        // The ends that the editor keeps are not given to the shell: the
        // shell would hold them open, and the console would never know
        // that the user is done.
        SetHandleInformation(inputWrite, HANDLE_FLAG_INHERIT, 0);
        SetHandleInformation(outputRead, HANDLE_FLAG_INHERIT, 0);
        CloseHandle(inputRead);
        CloseHandle(outputWrite);

        // The room of the command has to hold the whole path of the shell:
        // windows writes that path into the room of the command.
        wchar_t cmd[512];
        _snwprintf_s(cmd, sizeof(cmd) / sizeof(cmd[0]), _TRUNCATE, L"%s",
                     shellCommandOf().c_str());

        // The folder of the workspace.
        const std::wstring wCwd = shellFolderOf(cwd);
        LPCWSTR pCwd = wCwd.empty() ? NULL : wCwd.c_str();

        // The room of the child. It is the room with the list of the things
        // that the child inherits, and the console is one of them: the
        // child is told that its console is this console and not the
        // console of the editor.
        STARTUPINFOEXW si;
        ZeroMemory(&si, sizeof(si));
        si.StartupInfo.cb = sizeof(si);

        // The child must not keep the words of the editor.
        //
        // When the child inherits the standard handles of the editor, it
        // writes its prompt into them and not into the console: the prompt
        // goes past the terminal, the console stays empty, and the command
        // that the user types is never run. The handles are therefore given
        // as empty ones, and the console of the editor takes their place.
        si.StartupInfo.dwFlags |= STARTF_USESTDHANDLES;
        si.StartupInfo.hStdInput = NULL;
        si.StartupInfo.hStdOutput = NULL;
        si.StartupInfo.hStdError = NULL;

        // The list of the things that the child inherits.
        SIZE_T attributeSize = 0;
        InitializeProcThreadAttributeList(NULL, 1, 0, &attributeSize);
        LPPROC_THREAD_ATTRIBUTE_LIST attributes =
            static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(
                HeapAlloc(GetProcessHeap(), 0, attributeSize));
        if (!attributes) {
            error = "the list of the things of the console could not be made";
            ClosePseudoConsole(console);
            CloseHandle(inputWrite);
            CloseHandle(outputRead);
            return false;
        }
        if (!InitializeProcThreadAttributeList(attributes, 1, 0, &attributeSize) ||
            !UpdateProcThreadAttribute(attributes, 0,
                                       PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE,
                                       console, sizeof(console), NULL, NULL)) {
            DeleteProcThreadAttributeList(attributes);
            HeapFree(GetProcessHeap(), 0, attributes);
            error = "the console could not be given to the shell";
            ClosePseudoConsole(console);
            CloseHandle(inputWrite);
            CloseHandle(outputRead);
            return false;
        }
        si.lpAttributeList = attributes;

        PROCESS_INFORMATION piProcInfo;
        ZeroMemory(&piProcInfo, sizeof(piProcInfo));

        // The child is given the console and nothing else.
        //
        // The pipes are *not* given to it as its own words: the echo of the
        // console and the words of the shell would fight over them, the
        // keys of the user would be echoed and never reach the shell, and
        // the command would be written on the screen and never run.
        //
        // The handles are not inherited either. The child keeps the ones it
        // is given, and the ones of the editor would stay open in it: the
        // console would wait for a writer that never comes.
        const BOOL started = CreateProcessW(
            NULL, cmd, NULL, NULL, FALSE,
            CREATE_UNICODE_ENVIRONMENT | EXTENDED_STARTUPINFO_PRESENT,
            NULL, pCwd, &si.StartupInfo, &piProcInfo);

        DeleteProcThreadAttributeList(attributes);
        HeapFree(GetProcessHeap(), 0, attributes);

        if (!started) {
            error = "the shell of the editor could not be started";
            ClosePseudoConsole(console);
            CloseHandle(inputWrite);
            CloseHandle(outputRead);
            return false;
        }

        // The ends of the pipes that the editor keeps are now held in the
        // members of the class: they stay open as long as the shell lives.
        m_hIn_Wr = inputWrite;
        m_hOut_Rd = outputRead;
        m_console = console;
        m_hasConsole = true;

        m_hProcess = piProcInfo.hProcess;
        CloseHandle(piProcInfo.hThread);

        // The shell is taken away with everything it started.
        m_hJob = CreateJobObject(NULL, NULL);
        if (m_hJob) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli = { 0 };
            jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            SetInformationJobObject(m_hJob, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
            AssignProcessToJobObject(m_hJob, m_hProcess);
        }
        return true;
    }

    // Starts the shell with plain pipes.
    //
    // This is the way of the systems of windows that have no console of the
    // pseudoconsole. The shell reads the keys as they come and writes its
    // words as it has them: a real shell, that runs the commands of the
    // user. It has no colours and no cursor, though.
    bool TerminalProcess::startWithPipes(const std::string& cwd, std::string& error) {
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

        wchar_t cmd[512];
        _snwprintf_s(cmd, sizeof(cmd) / sizeof(cmd[0]), _TRUNCATE, L"%s",
                     shellCommandOf().c_str());

        const std::wstring wCwd = shellFolderOf(cwd);
        LPCWSTR pCwd = wCwd.empty() ? NULL : wCwd.c_str();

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

        m_hIn_Rd = hInRd;
        m_hIn_Wr = hInWr;
        m_hOut_Rd = hOutRd;
        m_hOut_Wr = hOutWr;
        m_hasConsole = false;

        m_hProcess = piProcInfo.hProcess;
        CloseHandle(piProcInfo.hThread);

        // The shell is taken away with everything it started.
        m_hJob = CreateJobObject(NULL, NULL);
        if (m_hJob) {
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli = { 0 };
            jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            SetInformationJobObject(m_hJob, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli));
            AssignProcessToJobObject(m_hJob, m_hProcess);
        }
        return true;
    }

#endif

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

        // The console is closed after the shell is gone: a console that is
        // closed while the shell still writes into it makes the shell wait
        // for ever.
        if (m_console) {
            ClosePseudoConsole(m_console);
            m_console = nullptr;
        }
#else
        // The shell is taken away with everything it started: the shell is
        // the head of a group of its own, so the whole group is asked to
        // stop.
        if (m_pid > 0) {
            kill(-m_pid, SIGTERM);
            kill(m_pid, SIGTERM);
            m_pid = -1;
        }
#endif

        // The threads of the terminal are waited for before the editor is
        // done with it. The console is closed above, so the reader sees the
        // end of the words of the shell and comes back on its own.
        if (m_writeThread.joinable()) {
            m_writeThread.join();
        }
        if (m_readThread.joinable()) {
            m_readThread.join();
        }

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
#else
        if (m_master >= 0) {
            close(m_master);
            m_master = -1;
        }
#endif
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

    // The end of a line, the way the shell of the user expects it.
    //
    // The page sends the enter key as a carriage return, the way a
    // terminal on the web does it.
    //
    // A shell that has a console of its own expects the carriage return,
    // the way the keyboard of the user sends it: the console turns it into
    // the end of the line itself. A carriage return that is followed by a
    // line feed is one key and not two, so the line feed is taken away.
    //
    // A shell that reads a stream of words ends a line with a line feed: a
    // carriage return on its own is a key that moves the cursor to the
    // first place of the line, and the shell waits for ever for the end of
    // the command. That is the way the shell of windows is given its keys
    // when it has no console.
    std::string TerminalProcess::withEnterAsLineEnd(const std::string& input) const {
        std::string out;
        out.reserve(input.size());
        for (size_t i = 0; i < input.size(); ++i) {
            if (input[i] == '\r') {
#ifdef _WIN32
                if (m_hasConsole) {
                    // A console wants the carriage return of the keyboard.
                    if (i + 1 < input.size() && input[i + 1] == '\n') {
                        // One key, not two: the line feed is taken away.
                        out += '\r';
                        ++i;
                        continue;
                    }
                    out += '\r';
                    continue;
                }
                // A carriage return that is already followed by a line feed
                // is left alone.
                if (i + 1 < input.size() && input[i + 1] == '\n') {
                    out += '\r';
                    continue;
                }
                out += '\n';
                continue;
#else
                if (i + 1 < input.size() && input[i + 1] == '\n') {
                    // One key, not two: the line feed is taken away.
                    out += '\r';
                    ++i;
                    continue;
                }
                out += '\r';
                continue;
#endif
            }
#ifdef _WIN32
            // A console ends a line with the carriage return of the
            // keyboard. A line feed on its own is a key that moves the
            // cursor down and the shell never sees the end of the command.
            if (m_hasConsole && input[i] == '\n') {
                out += '\r';
                continue;
            }
#endif
            out += input[i];
        }
        return out;
    }

    void TerminalProcess::resize(int cols, int rows) {
        m_cols = cols;
        m_rows = rows;

#ifdef _WIN32
        // The console of the shell is told the size of the panel: the
        // programs that want the whole screen ask for it.
        if (m_console) {
            COORD size;
            size.X = static_cast<SHORT>(m_cols > 0 ? m_cols : 80);
            size.Y = static_cast<SHORT>(m_rows > 0 ? m_rows : 30);
            ResizePseudoConsole(m_console, size);
        }
#else
        // The shell has a console of its own: the size of the console is
        // told to it, and it is told that the size has changed.
        if (m_master >= 0) {
            struct winsize size;
            size.ws_col = static_cast<unsigned short>(m_cols);
            size.ws_row = static_cast<unsigned short>(m_rows);
            size.ws_xpixel = 0;
            size.ws_ypixel = 0;
            ioctl(m_master, TIOCSWINSZ, &size);
            if (m_pid > 0) kill(-m_pid, SIGWINCH);
        }
#endif
    }

    // Reads the words of the shell.
    //
    // The words come from the pipe of the shell: the shell writes into it,
    // and the editor reads what comes out.
    void TerminalProcess::readLoop() {
#ifdef _WIN32
        int currentTimeout = 100;
        const int maxTimeout = 1000;
        const int idleThresholdMs = 5000;
        auto lastDataTime = std::chrono::steady_clock::now();
        
        while (m_running) {
            HANDLE handle = m_hOut_Rd;
            if (!handle) break;

            // The wait adapts: short when data is flowing, longer when idle.
            // The result is kept: a handle that is already signalled (a shell
            // that has exited, or a console at rest) makes this return at once,
            // and the loop must not spin on that.
            const DWORD waitRes = WaitForSingleObject(handle, currentTimeout);

            DWORD available = 0;
            if (!PeekNamedPipe(handle, nullptr, 0, nullptr, &available, nullptr)) {
                // The pipe is closed: the shell is gone.
                m_hOut_Rd = nullptr;
                continue;
            }
            
            if (available > 0) {
                // Data available: reset to fast polling.
                currentTimeout = 100;
                lastDataTime = std::chrono::steady_clock::now();
                
                if (available > 65536) available = 65536;
                std::string buffer;
                buffer.resize(available);
                DWORD read = 0;
                if (!ReadFile(handle, buffer.data(), available, &read, nullptr)) {
                    // Bytes were promised but the read failed: the pipe is
                    // broken (the shell is gone). Retrying would spin a core.
                    m_hOut_Rd = nullptr;
                    continue;
                }
                buffer.resize(read);
                if (!buffer.empty() && m_outputCallback) {
                    m_outputCallback(buffer);
                }
            } else {
                // No data: check if we should slow down polling.
                auto now = std::chrono::steady_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastDataTime).count();
                if (elapsed > idleThresholdMs && currentTimeout < maxTimeout) {
                    currentTimeout = std::min(currentTimeout * 2, maxTimeout);
                }
                // When the wait above returned at once (the handle is signalled
                // but there is nothing to read) the loop would otherwise run
                // free and burn a whole core. Give the slice back to the OS.
                if (waitRes != WAIT_TIMEOUT) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(currentTimeout));
                }
            }
        }
#else
        // The words come out of the console of the shell. The read waits
        // for the words: the console is closed when the shell is gone.
        //
        // The wait adapts: short when data is flowing, longer when idle.
        int currentTimeout = 100;
        const int maxTimeout = 1000;
        const int idleThresholdMs = 5000;
        auto lastDataTime = std::chrono::steady_clock::now();
        
        while (m_running) {
            const int handle = m_master;
            if (handle < 0) break;

            struct pollfd waiting;
            waiting.fd = handle;
            waiting.events = POLLIN;
            waiting.revents = 0;
            const int ready = poll(&waiting, 1, currentTimeout);
            
            if (ready > 0) {
                // Data available: reset to fast polling.
                currentTimeout = 100;
                lastDataTime = std::chrono::steady_clock::now();
                
                char buffer[8192];
                const ssize_t got = read(handle, buffer, sizeof(buffer));
                if (got > 0) {
                    if (m_outputCallback) {
                        m_outputCallback(std::string(buffer, static_cast<size_t>(got)));
                    }
                    continue;
                }
                if (got < 0 && errno == EINTR) continue;
                break;
            } else if (ready == 0) {
                // Timeout: check if we should slow down polling.
                auto now = std::chrono::steady_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastDataTime).count();
                if (elapsed > idleThresholdMs && currentTimeout < maxTimeout) {
                    currentTimeout = std::min(currentTimeout * 2, maxTimeout);
                }
            } else {
                // Error
                if (errno == EINTR) continue;
                break;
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
                    m_writeSignal.wait_for(lock, std::chrono::milliseconds(500));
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
#else
        while (m_running) {
            std::string text;
            {
                std::unique_lock<std::mutex> lock(m_writeMutex);
                if (m_writeQueue.empty()) {
                    m_writeSignal.wait_for(lock, std::chrono::milliseconds(500));
                    continue;
                }
                text = m_writeQueue.front();
                m_writeQueue.pop_front();
            }

            const int handle = m_master;
            if (handle < 0) continue;

            size_t sent = 0;
            while (sent < text.size()) {
                const ssize_t wrote = write(handle, text.data() + sent, text.size() - sent);
                if (wrote > 0) {
                    sent += static_cast<size_t>(wrote);
                    continue;
                }
                if (wrote < 0 && errno == EINTR) continue;
                break;
            }
        }
#endif
    }

} // namespace vrutti::core::terminal
