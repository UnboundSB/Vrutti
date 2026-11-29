#include <iostream>
#include <string>
#include <vector>
#include <filesystem>

#include "ui/compositor/Window.h"
#include "core/ipc/ExtensionHostSpawner.h"
#include "core/ipc/IPCClient.h"
#include "core/ipc/VSCodeProtocol.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

    // The number of the process.
    //
    // The name of the pipe of the extension host is made of it, so that two
    // editors that run at the same time never share the same pipe.
    int processId() {
#ifdef _WIN32
        return static_cast<int>(GetCurrentProcessId());
#else
        return static_cast<int>(getpid());
#endif
    }

} // namespace

int main(int argc, char* argv[]) {
    // Unbuffered stdout: the diagnostics of the extension host handshake are
    // worthless if they sit in a buffer when the process is terminated.
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    std::cout << "--- Vrutti IDE Core ---" << std::endl;
    
    std::string initialWorkspace;
    if (argc > 1) {
        std::filesystem::path wp(argv[1]);
        initialWorkspace = std::filesystem::absolute(wp).string();
    } else {
        initialWorkspace = "";
    }

    // The working folder of the program is the place of the program: the
    // names of the files of the installation are relative to it.
    {
#ifdef _WIN32
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
        std::filesystem::path exePath(buffer);
        std::filesystem::path basePath = exePath.parent_path();
        if (basePath.filename() == "build") {
            basePath = basePath.parent_path();
        }
        SetCurrentDirectoryA(basePath.string().c_str());
#else
        std::error_code error;
        std::filesystem::path self = std::filesystem::read_symlink("/proc/self/exe", error);
        if (!error && !self.empty()) {
            std::filesystem::path basePath = self.parent_path();
            if (basePath.filename() == "build") {
                basePath = basePath.parent_path();
            }
            std::filesystem::current_path(basePath, error);
        }
#endif
    }

    // Initialize IPC Client for Extension Host (per-instance pipe to avoid collisions)
    std::string pipeName = "vrutti_pipe_" + std::to_string(processId());
    vrutti::core::ipc::IPCClient ipc(pipeName);

    // Wire up VSCodeProtocol. The protocol layer owns the extension host
    // handshake, so it must be initialised *before* the listener starts --
    // otherwise the "ready" frame can arrive before the handler is registered.
    vrutti::core::ipc::VSCodeProtocol vsProtocol(&ipc);
    vsProtocol.setWorkspaceFolder(initialWorkspace);
    vsProtocol.initialize();

    ipc.start();

    // The extension host is started in the same way everywhere: the address
    // of the pipe is an argument of the program, and there is no shell
    // anywhere.
    {
        std::string spawnError;
        if (!vrutti::core::ipc::ExtensionHostSpawner::spawn(pipeName, spawnError)) {
            std::cerr << "[Core] Failed to spawn Node.js Extension Host: "
                      << spawnError << std::endl;
        }
    }

    // Launch UI
    vrutti::ui::Window window(1280, 720, "Vrutti IDE", &ipc, initialWorkspace);
    if (!window.init()) {
        std::cerr << "Failed to initialize UI window!" << std::endl;
        return 1;
    }

    // Run the main IDE render loop
    window.run();

    return 0;
}
