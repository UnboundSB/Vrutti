#pragma once
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/types.h>
#endif

namespace vrutti::core::terminal {

    class TerminalProcess {
    public:
        using OutputCallback = std::function<void(const std::string&)>;

        TerminalProcess();
        ~TerminalProcess();

        // Starts a shell.
        //
        // The reason of a failure is given back, so that the page may say
        // what went wrong instead of showing a terminal that stays empty.
        bool start(const std::string& cwd, OutputCallback callback, std::string& error);

        void stop();

        // Sends what the user typed to the shell.
        void writeInput(const std::string& input);

        void resize(int cols, int rows);

    private:
        int m_cols = 120;
        int m_rows = 30;

        // Turns the enter key of the page into the end of a line that the
        // shell understands.
        std::string withEnterAsLineEnd(const std::string& input) const;

        // Reads the words of the shell.
        void readLoop();

        // Sends the keys of the user.
        void writeLoop();

        std::atomic<bool> m_running{false};
        std::thread m_readThread;
        std::thread m_writeThread;

        OutputCallback m_outputCallback;

        // The keys that wait to be sent.
        std::mutex m_writeMutex;
        std::condition_variable m_writeSignal;
        std::deque<std::string> m_writeQueue;

#ifdef _WIN32
        // The console of the shell.
        //
        // The shell of windows is a program of the console: it writes with
        // the calls of the console and it reads the keys with them. When it
        // is given a console that lives in a pipe -- the console of windows
        // that the editor makes with `CreatePseudoConsole` -- it believes
        // that it is in the console of the user: it writes its colours, it
        // moves its cursor, and the programs that want the whole screen
        // have it.
        //
        // The console has to be given the right way. The child must not be
        // given the pipes as its own words: the echo of the console and the
        // words of the shell then fight over the same pipes, the keys of the
        // user are echoed and never reach the shell, and the command is
        // written on the screen and is never run.
        //
        // The ends of the pipes:
        //   m_hIn_Wr  -- the editor writes the keys of the user here
        //   m_hOut_Rd -- the editor reads the words of the shell here
        //
        // The ends that the editor keeps stay open as long as the shell
        // lives: the shell needs them.
        HANDLE m_hIn_Rd = NULL;
        HANDLE m_hIn_Wr = NULL;
        HANDLE m_hOut_Rd = NULL;
        HANDLE m_hOut_Wr = NULL;

        // The console of the shell, when windows could make one.
        //
        // It is empty when the shell was given plain pipes, which is the
        // way of the systems of windows that are older than the console of
        // the pseudoconsole.
        HPCON m_console = nullptr;

        // Tells whether the shell has a console of its own.
        //
        // The end of a line is not the same in the two ways: a console
        // wants the carriage return of the keyboard of the user, and a pipe
        // wants the line feed of a stream of words.
        bool m_hasConsole = false;

        HANDLE m_hProcess = NULL;
        HANDLE m_hJob = NULL;

        // Starts the shell with a console of its own.
        bool startWithConsole(const std::string& cwd, std::string& error);

        // Starts the shell with plain pipes, for the systems of windows
        // that have no console of the pseudoconsole.
        bool startWithPipes(const std::string& cwd, std::string& error);
#else
        // The console of the shell.
        //
        // On the other systems the shell is given a console of its own --
        // a pair of ends of a terminal -- so that it writes its prompt,
        // its colours and its questions the way it does in a terminal of
        // the user. The editor holds the master end and reads from it and
        // writes to it; the shell holds the other end.
        int m_master = -1;
        pid_t m_pid = -1;
#endif
    };

} // namespace vrutti::core::terminal
