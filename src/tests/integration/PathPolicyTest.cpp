// -----------------------------------------------------------------------------
// PathPolicyTest -- the paths that the page may reach.
//
// The page of the editor is not a trusted caller. It draws the editor, and it
// holds the text of the user, but it is also the place where the words and
// the code of a stranger may end up.
//
// Every path that comes from the page therefore has to be resolved inside a
// root that the editor owns before it is used. The test says that:
//
//   * the folder that is open may be read and written in,
//   * a path that walks out of it with ".." is refused,
//   * a path that is somewhere else on the disk is refused,
//   * the folder itself is not a thing that the page may write,
//   * a link that points out of the folder is refused,
//   * a file that the user has opened may be read and written, and its
//     folder may not,
//   * the page may only name the folder that the user has picked.
//
// The test reads the source of the window as well: a binding that takes a
// path without asking the policy would open the whole disk to the page, and
// the rule has to hold for every binding, not only for the ones that the
// test happens to know.
// -----------------------------------------------------------------------------

#include "../../core/fs/PathPolicy.h"
#include "../../core/workspace/WorkspaceState.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using vrutti::core::fs::PathPolicy;
using vrutti::core::workspace::WorkspaceState;

#ifndef VRUTTI_SOURCE_DIR
#define VRUTTI_SOURCE_DIR "."
#endif

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool condition, const std::string& what) {
    ++g_checks;
    if (condition) {
        std::cout << "  [PASS] " << what << "\n";
    } else {
        std::cerr << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

std::string readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return "";
    std::ostringstream out;
    out << file.rdbuf();
    return out.str();
}

// The piece of the source of the window that belongs to one binding.
//
// The binding starts at its name and ends at the next one.
std::string bindingOf(const std::string& source, const std::string& name) {
    const size_t start = source.find("w->bind(\"" + name + "\"");
    if (start == std::string::npos) return "";
    const size_t next = source.find("w->bind(", start + 1);
    if (next == std::string::npos) return source.substr(start);
    return source.substr(start, next - start);
}

} // namespace

int main() {
    std::cout << "[PathPolicyTest] The paths that the page may reach.\n\n";

    namespace fs = std::filesystem;

    // A folder of the test, and a folder beside it.
    const fs::path base = fs::temp_directory_path() / "vrutti_path_policy_test";
    const fs::path workspace = base / "workspace";
    const fs::path outside = base / "outside";
    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(workspace / "sub", ec);
    fs::create_directories(outside, ec);

    {
        std::ofstream file(workspace / "hello.txt", std::ios::binary);
        file << "hello";
    }
    {
        std::ofstream file(outside / "secret.txt", std::ios::binary);
        file << "secret";
    }

    WorkspaceState& state = WorkspaceState::getInstance();
    state.setFolder("");
    PathPolicy::reset();

    // --- the roots of the editor ----------------------------------------------
    std::cout << "-- the roots of the editor\n";
    {
        // With no folder open, the page may reach nothing of the disk.
        check(PathPolicy::resolveForRead((workspace / "hello.txt").string()).empty(),
              "with no folder open, a file of the disk is out of reach");
        check(PathPolicy::resolveForWrite((workspace / "hello.txt").string()).empty(),
              "with no folder open, a file of the disk may not be written");

        state.setFolder(workspace.string());
        check(state.folder() == workspace.string(),
              "the folder that is open is kept");

        check(!PathPolicy::resolveForRead((workspace / "hello.txt").string()).empty(),
              "a file of the folder that is open may be read");
        check(!PathPolicy::resolveForWrite((workspace / "hello.txt").string()).empty(),
              "a file of the folder that is open may be written");
        check(!PathPolicy::resolveForRead((workspace / "sub").string()).empty(),
              "a folder below the folder that is open may be read");
        check(!PathPolicy::resolveForWrite((workspace / "sub" / "new.txt").string()).empty(),
              "a file below the folder that is open may be written");

        // The folder itself may be read -- the explorer lists it -- but it
        // may not be written: the page may not take the folder away.
        check(!PathPolicy::resolveForRead(workspace.string()).empty(),
              "the folder that is open may be read");
        check(PathPolicy::resolveForWrite(workspace.string()).empty(),
              "the folder that is open may not be written");
    }

    // --- the paths that walk out ----------------------------------------------
    std::cout << "\n-- the paths that walk out\n";
    {
        const fs::path escape = workspace / "sub" / ".." / ".." / "outside" / "secret.txt";
        check(PathPolicy::resolveForRead(escape.string()).empty(),
              "a path that walks out with \"..\" may not be read");
        check(PathPolicy::resolveForWrite(escape.string()).empty(),
              "a path that walks out with \"..\" may not be written");

        check(PathPolicy::resolveForRead((outside / "secret.txt").string()).empty(),
              "a file of another folder may not be read");
        check(PathPolicy::resolveForWrite((outside / "secret.txt").string()).empty(),
              "a file of another folder may not be written");

        check(PathPolicy::resolveForRead("").empty(),
              "an empty path is not a path");
        check(PathPolicy::resolveForWrite("").empty(),
              "an empty path is not a path to write");
    }

    // --- the link that points out ---------------------------------------------
    std::cout << "\n-- the link that points out\n";
    {
        const fs::path link = workspace / "link-out";
        fs::remove(link, ec);
        std::error_code linkError;
        fs::create_directory_symlink(outside, link, linkError);
        if (linkError) {
            std::cout << "  [SKIP] the system does not let a link be made here\n";
        } else {
            check(PathPolicy::resolveForRead((link / "secret.txt").string()).empty(),
                  "a link that points out of the folder may not be read");
            check(PathPolicy::resolveForWrite((link / "secret.txt").string()).empty(),
                  "a link that points out of the folder may not be written");
            fs::remove(link, ec);
        }
    }

    // --- the files that the user has opened -----------------------------------
    std::cout << "\n-- the files that the user has opened\n";
    {
        const fs::path outsideFile = outside / "chosen.txt";
        {
            std::ofstream file(outsideFile, std::ios::binary);
            file << "chosen by the user";
        }

        check(PathPolicy::resolveForRead(outsideFile.string()).empty(),
              "before the user opens it, the file is out of reach");

        PathPolicy::rememberUserFile(outsideFile);
        check(!PathPolicy::resolveForRead(outsideFile.string()).empty(),
              "a file that the user has opened may be read");
        check(!PathPolicy::resolveForWrite(outsideFile.string()).empty(),
              "a file that the user has opened may be written back");

        // The folder of the file is not a root: one file is not the folder.
        check(PathPolicy::resolveForRead(outside.string()).empty(),
              "the folder of the file that the user opened may not be read");
        check(PathPolicy::resolveForWrite(outside.string()).empty(),
              "the folder of the file that the user opened may not be written");
    }

    // --- the folder that the editor works in ----------------------------------
    std::cout << "\n-- the folder that the editor works in\n";
    {
        const fs::path other = base / "other";

        check(PathPolicy::mayOpenFolder(workspace),
              "the folder that is open may be opened again");
        check(!PathPolicy::mayOpenFolder(other),
              "a folder that the user did not pick may not be opened");

        PathPolicy::rememberChosenFolder(other);
        check(PathPolicy::mayOpenFolder(other),
              "the folder that the user picked may be opened");
        check(!PathPolicy::mayOpenFolder(base),
              "another folder may not be opened");

        // The answer of a refused folder says nothing about the disk.
        check(!PathPolicy::mayOpenFolder(fs::path("")),
              "an empty folder is not a folder");
    }

    // --- the limits ------------------------------------------------------------
    std::cout << "\n-- the limits\n";
    {
        check(PathPolicy::kMaxPageFileBytes == 64ull * 1024ull * 1024ull,
              "the biggest file of the page is sixty-four mebibytes");
        check(PathPolicy::kMaxPageFileBytes > 0,
              "the limit of the page is a number and not a zero");
    }

    // --- the rule about the source of the window ------------------------------
    std::cout << "\n-- the rule about the source of the window\n";
    {
        const std::string source = readFile(std::string(VRUTTI_SOURCE_DIR) +
                                            "/src/ui/compositor/Window.cpp");
        check(!source.empty(), "the source of the window is there");

        // Every binding that takes a path from the page has to ask the
        // policy. A binding that does not would hand the whole disk to the
        // page.
        const std::vector<std::string> guarded = {
            "vruttiReadDirectory",
            "vruttiCreateFile",
            "vruttiDeleteFile",
            "vruttiRenameFile",
            "vruttiCreateFolder",
            "vruttiReadFile",
            "vruttiWriteFile",
            "vruttiPathExists",
            "vruttiGitCommand",
            "vruttiRunFile",
            "vruttiSearchAsync",
            "vruttiSetWorkspaceFolder",
        };
        for (const std::string& name : guarded) {
            const std::string body = bindingOf(source, name);
            check(!body.empty() &&
                  (body.find("pagePathForRead") != std::string::npos ||
                   body.find("pagePathForWrite") != std::string::npos ||
                   body.find("PathPolicy::mayOpenFolder") != std::string::npos),
                  "the binding \"" + name + "\" asks the policy before it touches the disk");
        }

        // The helpers of the window are the only way to a path of the page.
        check(source.find("std::filesystem::directory_iterator(path)") == std::string::npos,
              "no binding walks a folder that the page named");
        check(source.find("std::ifstream f(path") == std::string::npos,
              "no binding reads a file that the page named");
        check(source.find("std::ofstream f(path") == std::string::npos,
              "no binding writes a file that the page named");
    }

    state.setFolder("");
    PathPolicy::reset();
    fs::remove_all(base, ec);

    std::cout << "\n";
    if (g_failures > 0) {
        std::cerr << "[PathPolicyTest] FAILED (" << g_failures << " of "
                  << g_checks << " checks)\n";
        return 1;
    }
    std::cout << "[PathPolicyTest] OK: " << g_checks << " checks\n";
    return 0;
}
