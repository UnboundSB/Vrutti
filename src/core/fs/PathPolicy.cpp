#include "PathPolicy.h"

#include "core/extensions/ExtensionService.h"
#include "core/workspace/WorkspaceState.h"

#include <algorithm>
#include <cctype>
#include <mutex>

namespace vrutti::core::fs {

    namespace {

        // The name of the file system is written out in full here.
        //
        // The short name "fs" would be this very folder -- `vrutti::core::fs`
        // -- and a name that is looked up inside it would find itself.
        namespace file_system = std::filesystem;

        // The files that the user has opened, and the folder that the user
        // has picked.
        //
        // They are the roots that the user makes with a dialog of the system.
        // The page never adds a root by itself.
        struct UserState {
            std::mutex mutex;
            std::vector<file_system::path> files;
            file_system::path chosenFolder;
        };

        UserState& userState() {
            static UserState state;
            return state;
        }

        // The text of a path in a form that may be compared.
        //
        // The paths of windows do not care about the case, so the names are
        // compared without it there.
        std::string comparable(const file_system::path& path) {
            std::string text = path.generic_string();
#ifdef _WIN32
            std::transform(text.begin(), text.end(), text.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
#endif
            return text;
        }

        // Resolves a path: the links are followed and the ".." is put into
        // its plain form.
        //
        // The answer is empty when the path cannot be resolved at all.
        file_system::path resolved(const file_system::path& path) {
            if (path.empty()) return file_system::path();
            std::error_code error;
            file_system::path result = file_system::weakly_canonical(path, error);
            if (error) return file_system::path();
            return result;
        }

        // Tells whether the candidate is the root itself or is below it.
        bool sameOrBelow(const file_system::path& root, const file_system::path& candidate) {
            const std::string rootText = comparable(root);
            const std::string candidateText = comparable(candidate);
            if (rootText.empty() || candidateText.empty()) return false;
            if (rootText == candidateText) return true;
            if (candidateText.size() <= rootText.size()) return false;
            if (candidateText.compare(0, rootText.size(), rootText) != 0) return false;
            // The root has to end with a separator, or the candidate would
            // only share its first letters with it.
            return rootText.back() == '/' || rootText.back() == '\\' ||
                   candidateText[rootText.size()] == '/' ||
                   candidateText[rootText.size()] == '\\';
        }

    } // namespace

    std::vector<PathPolicy::Root> PathPolicy::roots(bool forWriting) {
        std::vector<Root> result;

        // The folder that is open. It is the root of everything the user
        // works on.
        const std::string folder = vrutti::core::workspace::WorkspaceState::getInstance().folder();
        if (!folder.empty()) {
            result.push_back({file_system::path(folder), true});
        }

        // The files that the user has opened. They may be read and written,
        // because the editor has to be able to save them.
        {
            UserState& state = userState();
            std::lock_guard<std::mutex> lock(state.mutex);
            for (const file_system::path& file : state.files) {
                result.push_back({file, false});
            }
        }

        if (!forWriting) {
            // The folder of the extensions. The page may read it: the icons
            // of the activity bar come from there. It may not write in it.
            result.push_back({vrutti::core::extensions::ExtensionService::userExtensionsDirectory(), true});
            result.push_back({vrutti::core::extensions::ExtensionService::builtinExtensionsDirectory(), true});
        }

        return result;
    }

    std::vector<std::filesystem::path> PathPolicy::readRoots() {
        std::vector<std::filesystem::path> result;
        for (const Root& root : roots(false)) {
            result.push_back(root.path);
        }
        return result;
    }

    std::vector<std::filesystem::path> PathPolicy::writeRoots() {
        std::vector<std::filesystem::path> result;
        for (const Root& root : roots(true)) {
            result.push_back(root.path);
        }
        return result;
    }

    std::filesystem::path PathPolicy::resolve(const std::string& path, bool forWriting) {
        if (path.empty()) return file_system::path();

        // A name that names a place of its own is a path that the page may
        // name: the workspace is named by an absolute path. It is resolved
        // and compared with the roots below.
        const file_system::path candidate = resolved(file_system::path(path));
        if (candidate.empty()) return file_system::path();

        for (const Root& root : roots(forWriting)) {
            const file_system::path rootPath = resolved(root.path);
            if (rootPath.empty()) continue;

            if (!root.folder) {
                // A root that is one file may only be reached itself.
                if (comparable(rootPath) == comparable(candidate)) return candidate;
                continue;
            }

            if (!sameOrBelow(rootPath, candidate)) continue;

            if (!forWriting) {
                // For reading, the root itself may be reached: the explorer
                // lists the folder that is open.
                return candidate;
            }

            // For writing, the root itself may not: the page may work in the
            // folder, but it may not take the folder itself away.
            if (comparable(rootPath) != comparable(candidate)) return candidate;
        }

        return file_system::path();
    }

    std::filesystem::path PathPolicy::resolveForRead(const std::string& path) {
        return resolve(path, false);
    }

    std::filesystem::path PathPolicy::resolveForWrite(const std::string& path) {
        return resolve(path, true);
    }

    void PathPolicy::rememberUserFile(const std::filesystem::path& file) {
        if (file.empty()) return;
        const file_system::path resolvedFile = resolved(file);
        if (resolvedFile.empty()) return;

        UserState& state = userState();
        std::lock_guard<std::mutex> lock(state.mutex);
        for (const file_system::path& known : state.files) {
            if (comparable(resolved(known)) == comparable(resolvedFile)) return;
        }
        state.files.push_back(resolvedFile);
    }

    void PathPolicy::rememberChosenFolder(const std::filesystem::path& folder) {
        if (folder.empty()) return;
        const file_system::path resolvedFolder = resolved(folder);
        if (resolvedFolder.empty()) return;

        UserState& state = userState();
        std::lock_guard<std::mutex> lock(state.mutex);
        state.chosenFolder = resolvedFolder;
    }

    bool PathPolicy::mayOpenFolder(const std::filesystem::path& folder) {
        if (folder.empty()) return false;
        const file_system::path resolvedFolder = resolved(folder);
        if (resolvedFolder.empty()) return false;

        // The folder that is open may always be opened again.
        const std::string current = vrutti::core::workspace::WorkspaceState::getInstance().folder();
        if (!current.empty() && comparable(resolved(file_system::path(current))) == comparable(resolvedFolder)) {
            return true;
        }

        UserState& state = userState();
        std::lock_guard<std::mutex> lock(state.mutex);
        if (state.chosenFolder.empty()) return false;
        return comparable(state.chosenFolder) == comparable(resolvedFolder);
    }

    void PathPolicy::reset() {
        UserState& state = userState();
        std::lock_guard<std::mutex> lock(state.mutex);
        state.files.clear();
        state.chosenFolder.clear();
    }

} // namespace vrutti::core::fs
