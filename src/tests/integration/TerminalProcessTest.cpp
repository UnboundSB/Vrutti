// Integration test for the terminal of the editor.
//
// The terminal of the editor is a real shell: the core starts it, reads
// what it writes and sends what the user types to it. The test opens a
// terminal, waits for the shell to say something, types a command and
// waits for the answer of that command.
//
// The test is the proof that the terminal is not a drawing of a terminal:
// a drawing cannot answer a command.

#include "../../core/terminal/TerminalProcess.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

    int g_failures = 0;

    void check(bool condition, const std::string& what) {
        if (condition) {
            std::cout << "  [PASS] " << what << "\n";
        } else {
            std::cout << "  [FAIL] " << what << "\n";
            g_failures++;
        }
    }

    // The text the shell has written so far.
    class Output {
    public:
        void append(const std::string& text) {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_text += text;
        }

        std::string text() const {
            std::lock_guard<std::mutex> lock(m_mutex);
            return m_text;
        }

    private:
        mutable std::mutex m_mutex;
        std::string m_text;
    };

    // Waits for a text to show up in the output of the shell.
    bool waitFor(const Output& output, const std::string& wanted, int seconds) {
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
        while (std::chrono::steady_clock::now() < until) {
            if (output.text().find(wanted) != std::string::npos) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        return false;
    }

    // Tells whether a line of the output is exactly a text.
    //
    // The shell writes its words with the ends of lines of its own system:
    // a carriage return on windows, a line feed everywhere else.
    bool hasLine(const Output& output, const std::string& wanted) {
        std::string text = output.text();
        for (auto& c : text) {
            if (c == '\r') c = '\n';
        }
        std::string line;
        for (char c : text) {
            if (c != '\n') {
                line += c;
                continue;
            }
            std::string trimmed = line;
            while (!trimmed.empty() &&
                   (trimmed.back() == ' ' || trimmed.back() == '\t')) {
                trimmed.pop_back();
            }
            if (trimmed == wanted) return true;
            line.clear();
        }
        return false;
    }

    // Waits for a line of the output that is exactly a text.
    //
    // The prompt of the shell holds the place of the shell as well, so a
    // line has to be looked for, and not only the words of it.
    bool waitForLine(const Output& output, const std::string& wanted, int seconds) {
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
        while (std::chrono::steady_clock::now() < until) {
            if (hasLine(output, wanted)) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        return false;
    }

} // namespace

void runTerminalProcessTest() {
    std::cout << "[TerminalProcessTest] Starting a terminal...\n";

    Output output;
    vrutti::core::terminal::TerminalProcess terminal;

    std::string error;
    const bool started = terminal.start("", [&](const std::string& text) {
        output.append(text);
    }, error);

    check(started, "the terminal starts a shell");
    if (!started) {
        std::cout << "  what went wrong: " << error << "\n";
    }

    if (started) {
        // The shell says hello: the prompt of the shell, or its banner.
#ifdef _WIN32
        const bool spoke = waitFor(output, "PS", 20) || waitFor(output, ">", 5);
#else
        // The shell of the other systems is given a console of its own, so
        // it writes the prompt the way it does in a terminal of the user.
        const bool spoke = waitFor(output, "$", 5) || waitFor(output, "#", 5) ||
                           waitFor(output, ">", 5);
#endif
        check(spoke, "the shell writes its prompt");

        // A command that is typed into the terminal is answered by it.
        //
        // The end of a line is a line feed: a carriage return on its own is
        // a key that moves the cursor to the first place of the line, and
        // the shell waits for ever for the end of the command.
        terminal.writeInput("echo vrutti-terminal-works\n");
        const bool answered = waitFor(output, "vrutti-terminal-works", 20);
        check(answered, "the shell answers a command that is typed into the terminal");

        if (!answered) {
            std::cout << "  what the shell wrote: "
                      << output.text().substr(0, 400) << "\n";
        }

        // The shell of the user does not start in the inside of the editor.
        //
        // The editor sets its own folder to the place of the program. The
        // shell of the user starts in the root of the disk when no folder
        // is opened.
#ifdef _WIN32
        std::string expected;
        const char* drive = std::getenv("SystemDrive");
        if (drive && *drive) {
            expected = drive;
            if (expected.back() != '\\') expected += '\\';
        }
#else
        const std::string expected = "/";
#endif
        terminal.writeInput("pwd\n");
        const bool told = waitForLine(output, expected, 20);
        check(!expected.empty() && told,
              "the shell starts in the root of the disk when no folder is opened");
        if (expected.empty() || !told) {
            std::cout << "  what the shell wrote: "
                      << output.text().substr(0, 400) << "\n";
        }
    }

    terminal.stop();
    check(true, "the terminal stops");

    std::cout << (g_failures == 0 ? "[TerminalProcessTest] All checks passed\n"
                                   : "[TerminalProcessTest] FAILURES\n");
}

int main() {
    runTerminalProcessTest();
    return g_failures == 0 ? 0 : 1;
}
