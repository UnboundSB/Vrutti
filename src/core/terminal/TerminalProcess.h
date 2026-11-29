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
        static std::string withEnterAsLineEnd(const std::string& input);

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
        // The pipes of the shell.
        //
        // The shell of windows is a program of the console: it writes with
        // the calls of the console and it reads the keys with them. When it
        // is given plain pipes instead, it reads the keys as they come and
        // writes its words as it has them -- a real shell, that runs the
        // commands of the user.
        //
        // The ends of the pipes:
        //   m_hIn_Rd  -- the shell reads the keys of the user here
        //   m_hIn_Wr  -- the editor writes the keys of the user here
        //   m_hOut_Rd -- the editor reads the words of the shell here
        //   m_hOut_Wr -- the shell writes its words here
        //
        // The ends that the editor keeps stay open as long as the shell
        // lives: the shell needs them.
        HANDLE m_hIn_Rd = NULL;
        HANDLE m_hIn_Wr = NULL;
        HANDLE m_hOut_Rd = NULL;
        HANDLE m_hOut_Wr = NULL;

        HANDLE m_hProcess = NULL;
        HANDLE m_hJob = NULL;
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
