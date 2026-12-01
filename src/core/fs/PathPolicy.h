// -----------------------------------------------------------------------------
// PathPolicy -- the paths that the page may reach.
//
// The page of the editor is not a trusted caller. It draws the editor and it
// holds the text of the user, but it is also the place where the words and
// the code of a stranger may end up: the page draws what an extension says,
// and a webview of an extension may run in it.
//
// Every path that comes from the page therefore has to be resolved inside a
// root that the editor owns before it is used. A path that is outside every
// root is refused, and the refusal says nothing: the answer of a refused
// path is the same as the answer of a path that is not there, so that the
// page cannot learn what is on the disk by asking.
//
// The roots are:
//
//   * the folder that is open -- the page may read it and write in it,
//   * the folder of the extensions -- the page may read it, because the
//     icons of the activity bar come from there, and may not write in it,
//   * every file that the user has opened -- the page may read that file
//     and write it back, because the editor has to be able to save it.
//
// A file that the user has opened is a root of its own and not its folder:
// opening one file of a folder does not open the folder.
//
// The folder that the editor works in may only be named by the page when the
// user has picked it in a dialog of the system. A page that could name any
// folder would make every folder of the disk a root.
//
// The paths are resolved before they are compared: the links are followed,
// so a link that points outside of a root is seen for what it is, and a name
// that walks up with ".." is seen for what it is too.
// -----------------------------------------------------------------------------
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace vrutti::core::fs {

    class PathPolicy {
    public:
        // The biggest file that the page may read or write.
        //
        // A file that is bigger is not read and not written: the page cannot
        // make the core take a piece of the memory of the machine.
        static constexpr unsigned long long kMaxPageFileBytes = 64ull * 1024ull * 1024ull;

        // The roots that the page may read.
        static std::vector<std::filesystem::path> readRoots();

        // The roots that the page may write.
        static std::vector<std::filesystem::path> writeRoots();

        // Resolves a path that the page gave, for reading.
        //
        // The answer is the resolved path, or an empty path when the page
        // may not reach it.
        static std::filesystem::path resolveForRead(const std::string& path);

        // Resolves a path that the page gave, for writing.
        //
        // The answer is the resolved path, or an empty path when the page
        // may not reach it. The folder that is open is a root for reading
        // but not for writing: the page may work in the folder, but it may
        // not take the folder itself away.
        static std::filesystem::path resolveForWrite(const std::string& path);

        // Remembers a file that the user has opened.
        //
        // The core calls this when the user picks a file in a dialog of the
        // system. The file becomes a root that the page may read and write,
        // because the editor has to be able to save it. The folder of the
        // file does not become a root: one file is not the folder.
        static void rememberUserFile(const std::filesystem::path& file);

        // Remembers the folder that the user has picked as the folder of the
        // editor.
        //
        // The core calls this when the user picks a folder in a dialog of
        // the system. Only that folder may be named by the page afterwards.
        static void rememberChosenFolder(const std::filesystem::path& folder);

        // Tells whether the page may name this folder as the folder of the
        // editor.
        //
        // The answer is yes for the folder that the user picked in a dialog
        // and for the folder that is already open. It is no for every other
        // folder: the page does not choose where the editor works.
        static bool mayOpenFolder(const std::filesystem::path& folder);

        // Forgets the folders and the files that the user has opened.
        //
        // The tests use it to start from a known state.
        static void reset();

    private:
        // One root of the policy.
        //
        // A root that is a folder may be reached and everything below it may
        // be reached. A root that is one file may only be reached itself.
        struct Root {
            std::filesystem::path path;
            bool folder = true;
        };

        static std::vector<Root> roots(bool forWriting);
        static std::filesystem::path resolve(const std::string& path, bool forWriting);
    };

} // namespace vrutti::core::fs
