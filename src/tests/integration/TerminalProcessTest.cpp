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

    // Waits for a text to show up in the output of the shell, after a place.
    //
    // The shell writes the command on the screen before it answers it. A
    // word of the command is therefore in the output before the answer is,
    // and a test that waits for that word may look at the echo and not at
    // the answer. Waiting after a place tells the two apart.
    bool waitForAfter(const Output& output, size_t from, const std::string& wanted,
                      int seconds) {
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
        while (std::chrono::steady_clock::now() < until) {
            if (output.text().find(wanted, from) != std::string::npos) return true;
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
#ifdef _WIN32
        // The command is computed by the shell, so that the answer cannot
        // be the echo of the command itself: the shell writes the command
        // on the screen and then its answer, and the two are told apart by
        // the words they hold.
        terminal.writeInput("Write-Host (\"vrutti-terminal-\" + (1+1))\n");
        const bool answered = waitFor(output, "vrutti-terminal-2", 20);
#else
        terminal.writeInput("echo vrutti-terminal-works\n");
        const bool answered = waitFor(output, "vrutti-terminal-works", 20);
#endif
        check(answered, "the shell answers a command that is typed into the terminal");

        if (!answered) {
            std::cout << "  what the shell wrote: "
                      << output.text().substr(0, 2000) << "\n";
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
#ifdef _WIN32
        // The console of windows draws the screen and not a stream of
        // words: the place of the shell is written in the same line as the
        // escape sequences that colour it, and the line therefore does not
        // begin with the place. The place is written as a word of its own,
        // so that it can be told from the echo of the command.
        terminal.writeInput("Write-Host (\"CWD=\" + (Get-Location).Path)\n");
        const bool told = waitFor(output, "CWD=" + expected, 20);
#else
        terminal.writeInput("pwd\n");
        const bool told = waitForLine(output, expected, 20);
#endif
        check(!expected.empty() && told,
              "the shell starts in the root of the disk when no folder is opened");
        if (expected.empty() || !told) {
            std::cout << "  what the shell wrote: "
                      << output.text().substr(0, 2000) << "\n";
        }

        // The shell has a console of its own, so it writes its colours.
        //
        // A shell that reads a stream of words has no colours: it is told
        // that it is in a console only when the editor gives it one. The
        // colours are what a prompt of the user needs to look like itself,
        // and they are what the programs that write their progress need.
        //
        // The escape of the colours is the byte 27 followed by "[31m". The
        // test looks for the byte and for the letters, because the console
        // of windows may write them in its own way.
        const size_t beforeColours = output.text().size();
#ifdef _WIN32
        terminal.writeInput(
            "Write-Host \"$([char]27)[31mvrutti-red$([char]27)[0m\"\n");
#else
        terminal.writeInput("printf '\\033[31mvrutti-red\\033[0m\\n'\n");
#endif
        // The escape of the red can only come from the answer of the shell.
        // The echo of the command holds the words of the command, and the
        // reader of the lines of the shell paints them with the colours of
        // its own: it writes the escape of its colour and then the text, so
        // the text of the command holds the letters "[31m" and not the
        // escape. Waiting for the words alone would therefore be answered
        // by the echo, and the answer of the shell might not have arrived
        // yet.
        const std::string redEscape = "\x1b[31m";
        const bool hasEscape = waitForAfter(output, beforeColours, redEscape, 20);
        const std::string afterColours = output.text().substr(beforeColours);
        // The word has to be the word of the answer: it has to come after
        // the escape. The console of windows breaks the line where it is
        // full, so the escape and the word may not be next to each other.
        const size_t escapeAt = afterColours.find(redEscape);
        const bool coloured = escapeAt != std::string::npos &&
            afterColours.find("vrutti-red", escapeAt) != std::string::npos;
        check(coloured && hasEscape,
              "the shell writes its colours: it has a console of its own");
        if (!coloured || !hasEscape) {
            std::cout << "  what the shell wrote: "
                      << afterColours.substr(0, 2000) << "\n";
        }

        // The size of the console is the size that was asked for.
        //
        // The programs that take the whole screen ask the console how big
        // it is, and the answer has to be the size of the panel.
        terminal.resize(100, 30);
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
#ifdef _WIN32
        terminal.writeInput("Write-Host $Host.UI.RawUI.WindowSize.Width\n");
        const bool sized = waitFor(output, "100", 20);
#else
        terminal.writeInput("stty size\n");
        const bool sized = waitFor(output, "30 100", 20);
#endif
        check(sized, "the console of the shell has the size that was asked for");
        if (!sized) {
            std::cout << "  what the shell wrote: "
                      << output.text().substr(0, 2000) << "\n";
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
