#include "WorkspaceState.h"

#include <filesystem>
#include <system_error>

namespace vrutti::core::workspace {

    WorkspaceState& WorkspaceState::getInstance() {
        static WorkspaceState instance;
        return instance;
    }

    bool WorkspaceState::setFolder(const std::string& path) {
        std::string wanted;

        if (!path.empty()) {
            std::error_code ec;
            std::filesystem::path candidate(path);

            // The name of a folder that is there is taken as it is given.
            // A name that is not there is refused: a folder that cannot be
            // opened cannot be the folder that is open.
            if (std::filesystem::is_directory(candidate, ec) && !ec) {
                std::filesystem::path absolute =
                    std::filesystem::absolute(candidate, ec);
                if (!ec) {
                    wanted = absolute.lexically_normal().string();
                } else {
                    wanted = candidate.lexically_normal().string();
                }
            } else {
                return false;
            }
        }

        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_folder = wanted;
        }
        return true;
    }

    std::string WorkspaceState::folder() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_folder;
    }

    std::string WorkspaceState::folderName() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_folder.empty()) return std::string();
        std::filesystem::path path(m_folder);
        std::string name = path.filename().string();
        if (name.empty()) name = m_folder;
        return name;
    }

} // namespace vrutti::core::workspace
