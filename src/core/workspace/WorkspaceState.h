#pragma once

#include <mutex>
#include <string>

namespace vrutti::core::workspace {

    // The folder that is open in the editor.
    //
    // The core keeps it, and the page asks the core about it. The page may
    // not decide on its own: the first terminal of the editor is made before
    // the page has heard of the folder, and a shell that starts in the wrong
    // place is a shell that the user has to move by hand every time.
    //
    // The folder is the truth of the editor. The search, the source control,
    // the tasks and the terminal all ask this piece of the core for it, so
    // that they all work in the same place.
    class WorkspaceState {
    public:
        // The one state of the editor. There is one editor in a process,
        // and one folder that is open in it.
        static WorkspaceState& getInstance();

        // Sets the folder that is open.
        //
        // An empty name means that no folder is open. A name that is not a
        // folder that is there is refused: the folder that was open stays
        // open, because a folder that is not there cannot be worked in.
        // The answer says whether the folder was taken.
        bool setFolder(const std::string& path);

        // The folder that is open, or an empty name when none is open.
        std::string folder() const;

        // The name of the folder that is open, without the path of it.
        std::string folderName() const;

    private:
        WorkspaceState() = default;
        WorkspaceState(const WorkspaceState&) = delete;
        WorkspaceState& operator=(const WorkspaceState&) = delete;

        mutable std::mutex m_mutex;
        std::string m_folder;
    };

} // namespace vrutti::core::workspace
