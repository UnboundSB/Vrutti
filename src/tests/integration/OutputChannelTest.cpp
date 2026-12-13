// -----------------------------------------------------------------------------
// OutputChannelTest -- proves that an extension can use an output channel.
//
// The surface behind `vscode.window.createOutputChannel` is the
// `MainThreadOutputService` actor. The host writes the words of a channel
// into a file and says how far it wrote:
//
//     createOutputChannel() -> MainThreadOutputService.$register
//     channel.append()      -> MainThreadOutputService.$update
//     channel.show()        -> MainThreadOutputService.$reveal
//     channel.hide()        -> MainThreadOutputService.$close
//     channel.dispose()     -> MainThreadOutputService.$dispose
//
// The core reads the new words out of the file and carries them to the view
// of the output. The words themselves go to the page over the bridge of the
// page, which this pipe cannot watch. What the suite proves over the real
// pipe: the id of the channel comes back, every call is answered, and a
// channel that is not there is never an error.
// -----------------------------------------------------------------------------

#include "../../core/ipc/IPCClient.h"
#include "../../core/ipc/VSCodeProtocol.h"
#include "../../core/ipc/VsCodeProxyIds.generated.h"
#include "ExtHostPipeClient.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

using vrutti::core::ipc::IPCClient;
using vrutti::core::ipc::VSCodeProtocol;
using vrutti::core::utils::JsonNode;
using vrutti::tests::PipeClient;
namespace proxy = vrutti::core::ipc::proxy;

namespace {

int g_failures = 0;

void check(bool condition, const std::string& message) {
    if (condition) {
        std::cout << "  [PASS] " << message << "\n";
    } else {
        std::cerr << "  [FAIL] " << message << "\n";
        g_failures++;
    }
}

// The URI of a native path, the way the extension host sends it.
std::string fileUri(const std::string& path) {
    std::string p = path;
    for (char& c : p) {
        if (c == '\\') c = '/';
    }
    if (p.size() >= 2 && p[1] == ':') {
        p[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(p[0])));
        p = "/" + p;
    }
    return "{\"scheme\":\"file\",\"authority\":\"\",\"path\":\"" + p +
           "\",\"query\":\"\",\"fragment\":\"\"}";
}

// Sends one request and returns the reply frame.
std::shared_ptr<JsonNode> call(PipeClient& client, int reqId, int proxyId,
                               const std::string& method, const std::string& argsJson) {
    const std::string request = "{\"type\":\"request\",\"reqId\":" + std::to_string(reqId) +
                                ",\"proxyId\":" + std::to_string(proxyId) +
                                ",\"method\":\"" + method + "\"" +
                                ",\"args\":" + argsJson + "}";
    if (!client.sendLine(request)) return nullptr;
    return vrutti::tests::awaitReply(client, reqId, 5000);
}

// The text that a reply carried.
std::string replyString(const std::shared_ptr<JsonNode>& frame) {
    auto res = frame ? frame->get("res") : nullptr;
    if (!res || res->type != JsonNode::Type::String) return "";
    return std::string(res->stringValue.data(), res->stringValue.length());
}

} // namespace

int main() {
    std::cout << "[OutputChannelTest] An extension must be able to write to"
                 " an output channel.\n\n";

    // A folder of its own, so the test never touches a file of the user.
    const fs::path root = fs::temp_directory_path() /
        ("vrutti_output_test_" + std::to_string(vrutti::tests::processId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);

    const std::string pipeName = "vrutti_test_output_" +
        std::to_string(vrutti::tests::processId());

    IPCClient ipc(pipeName);
    ipc.start();

    VSCodeProtocol protocol(&ipc);
    protocol.initialize();

    PipeClient client;
    if (!client.connect(pipeName, 5000)) {
        std::cerr << "  [FAIL] could not connect to the test pipe\n";
        return 1;
    }

    int nextReqId = 3000;
    auto nextId = [&]() { return nextReqId++; };

    // --- 1. the channel is registered and its id comes back -------------------
    const fs::path channelFile = root / "build.log";
    std::string firstId;
    {
        auto frame = call(client, nextId(), proxy::Main::MainThreadOutputService,
                          "$register",
                          "[\"Build\"," + fileUri(channelFile.string()) +
                          ",null,\"test.publisher.extension\"]");
        check(frame != nullptr, "the register call was answered");
        check(vrutti::tests::frameType(frame) == "reply",
              "the register call was answered with a reply, not an error (got " +
              vrutti::tests::frameType(frame) + ")");
        firstId = replyString(frame);
        check(!firstId.empty(),
              "the id of the channel comes back (got '" + firstId + "')");
    }

    // --- 2. a second channel gets an id of its own ----------------------------
    {
        auto frame = call(client, nextId(), proxy::Main::MainThreadOutputService,
                          "$register",
                          "[\"Tests\"," + fileUri((root / "tests.log").string()) +
                          ",null,\"test.publisher.extension\"]");
        const std::string secondId = replyString(frame);
        check(!secondId.empty() && secondId != firstId,
              "a second channel gets an id of its own");
    }

    // --- 3. an append of the channel is answered -------------------------------
    {
        const std::string text = "hello from the output channel\n";
        {
            std::ofstream out(channelFile, std::ios::binary);
            out << text;
        }
        const long long written =
            static_cast<long long>(fs::file_size(channelFile, ec));

        auto frame = call(client, nextId(), proxy::Main::MainThreadOutputService,
                          "$update",
                          "[\"" + firstId + "\",1," + std::to_string(written) + "]");
        check(frame != nullptr && vrutti::tests::frameType(frame) == "reply",
              "an append of the channel is answered");
    }

    // --- 4. the modes of replace and clear are answered ------------------------
    {
        auto replace = call(client, nextId(), proxy::Main::MainThreadOutputService,
                            "$update", "[\"" + firstId + "\",2]");
        check(replace != nullptr && vrutti::tests::frameType(replace) == "reply",
              "a replace of the channel is answered");

        auto clear = call(client, nextId(), proxy::Main::MainThreadOutputService,
                          "$update", "[\"" + firstId + "\",3]");
        check(clear != nullptr && vrutti::tests::frameType(clear) == "reply",
              "a clear of the channel is answered");
    }

    // --- 5. reveal and close are answered --------------------------------------
    {
        auto reveal = call(client, nextId(), proxy::Main::MainThreadOutputService,
                           "$reveal", "[\"" + firstId + "\",false]");
        check(reveal != nullptr && vrutti::tests::frameType(reveal) == "reply",
              "the reveal of the channel is answered");

        auto close = call(client, nextId(), proxy::Main::MainThreadOutputService,
                          "$close", "[\"" + firstId + "\"]");
        check(close != nullptr && vrutti::tests::frameType(close) == "reply",
              "the close of the channel is answered");
    }

    // --- 6. a channel that is not there is never an error ----------------------
    {
        auto update = call(client, nextId(), proxy::Main::MainThreadOutputService,
                           "$update", "[\"output-9999\",1,10]");
        check(update != nullptr && vrutti::tests::frameType(update) == "reply",
              "a write to a channel that is not there is not an error");

        auto dispose = call(client, nextId(), proxy::Main::MainThreadOutputService,
                            "$dispose", "[\"output-9999\"]");
        check(dispose != nullptr && vrutti::tests::frameType(dispose) == "reply",
              "the disposal of a channel that is not there is not an error");
    }

    // --- 7. the disposal of the channel ----------------------------------------
    {
        auto dispose = call(client, nextId(), proxy::Main::MainThreadOutputService,
                            "$dispose", "[\"" + firstId + "\"]");
        check(dispose != nullptr && vrutti::tests::frameType(dispose) == "reply",
              "the disposal of the channel is answered");
    }

    fs::remove_all(root, ec);

    if (g_failures == 0) {
        std::cout << "\n[OutputChannelTest] OK\n";
        return 0;
    }
    std::cerr << "\n[OutputChannelTest] " << g_failures << " check(s) failed\n";
    return 1;
}
