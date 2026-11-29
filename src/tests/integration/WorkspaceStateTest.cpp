// -----------------------------------------------------------------------------
// The folder that is open in the editor.
//
// The core keeps the folder that is open, and every part of the editor asks
// the core about it: the terminal, the search, the source control. The page
// may not decide on its own -- the first terminal is made before the page
// has heard of the folder, and a shell that starts in the wrong place is a
// shell that the user has to move by hand every time.
//
// The test checks the rules of the folder:
//
//   * no folder at all is a state of its own,
//   * a folder that is there is the folder that is open,
//   * a name that is not a folder that is there is refused, and the folder
//     that was open stays open,
//   * the name of the folder is the name of it, without the path.
// -----------------------------------------------------------------------------

#include "../../core/workspace/WorkspaceState.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using vrutti::core::workspace::WorkspaceState;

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

    // A folder of its own, that is taken away when the test is done.
    std::filesystem::path makeTemporaryFolder() {
        std::filesystem::path base =
            std::filesystem::temp_directory_path() / "vrutti-workspace-state";
        std::error_code ec;
        std::filesystem::remove_all(base, ec);
        std::filesystem::create_directories(base, ec);
        return base;
    }

} // namespace

int main() {
    std::cout << "[WorkspaceStateTest] The folder that is open.\n\n";

    auto& state = WorkspaceState::getInstance();

    // --- no folder at all ----------------------------------------------------
    std::cout << "-- no folder at all\n";
    {
        state.setFolder("");
        check(state.folder().empty(), "no folder is open when no folder is given");
        check(state.folderName().empty(), "no folder has no name");
    }

    // --- a folder that is there ----------------------------------------------
    std::cout << "\n-- a folder that is there\n";
    {
        const auto folder = makeTemporaryFolder();
        check(state.setFolder(folder.string()),
              "a folder that is there is taken as the folder that is open");
        check(state.folder() == std::filesystem::absolute(folder).lexically_normal().string(),
              "the folder that is open is the folder that was given");
        check(state.folderName() == folder.filename().string(),
              "the name of the folder is the name of it");
    }

    // --- a name that is not a folder -----------------------------------------
    std::cout << "\n-- a name that is not a folder\n";
    {
        const std::string open = state.folder();

        check(!state.setFolder("C:/this-folder-is-not-there-at-all"),
              "a folder that is not there is refused");
        check(state.folder() == open,
              "the folder that was open stays open when a bad name is given");

        // A file is not a folder either.
        std::error_code ec;
        const auto file = std::filesystem::temp_directory_path() / "vrutti-workspace-state-file.txt";
        std::ofstream out(file);
        out << "not a folder";
        out.close();
        check(!state.setFolder(file.string()),
              "a file is not a folder that can be opened");
        check(state.folder() == open,
              "the folder that was open stays open when a file is given");
        std::filesystem::remove(file, ec);
    }

    // --- the folder can be closed again --------------------------------------
    std::cout << "\n-- the folder can be closed again\n";
    {
        check(state.setFolder(""), "the folder can be closed");
        check(state.folder().empty(), "no folder is open after the folder is closed");
    }

    std::cout << "\n";
    if (g_failures == 0) {
        std::cout << "[WorkspaceStateTest] All checks passed\n";
        return 0;
    }
    std::cout << "[WorkspaceStateTest] FAILURES\n";
    return 1;
}
