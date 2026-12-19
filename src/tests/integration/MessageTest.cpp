// -----------------------------------------------------------------------------
// MessageTest -- proves that a message of an extension waits for the answer
// of the user, and that the answer reaches the extension.
//
// The surface is `MainThreadMessageService.$showMessage`:
//
//     window.showInformationMessage(msg, "One", "Two")
//         -> MainThreadMessageService.$showMessage
//         -> the page shows the words of it with the buttons of it
//         -> the user presses one
//         -> the number of the pressed button comes back as the answer
//
// The test drives the real router over the real named pipe, plays the part
// of the page -- it reads the event of the message and answers with the
// number of a button -- and asserts the answer of the call.
// -----------------------------------------------------------------------------

#include "../../core/ipc/IPCClient.h"
#include "../../core/ipc/VSCodeProtocol.h"
#include "../../core/ipc/VsCodeProxyIds.generated.h"
#include "ExtHostPipeClient.h"

#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

using vrutti::core::ipc::IPCClient;
using vrutti::core::ipc::VSCodeProtocol;
using vrutti::core::utils::JsonNode;
using vrutti::core::utils::JsonParser;
using vrutti::tests::PipeClient;
namespace proxy = vrutti::core::ipc::proxy;

namespace {

struct PageEvent {
    std::string method;
    std::shared_ptr<JsonNode> params;
};

std::mutex g_eventsMutex;
std::vector<PageEvent> g_events;

int g_failures = 0;

void check(bool condition, const std::string& message) {
    if (condition) {
        std::cout << "  [PASS] " << message << "\n";
    } else {
        std::cerr << "  [FAIL] " << message << "\n";
        g_failures++;
    }
}

// --- the JSON of the test ----------------------------------------------------

std::shared_ptr<JsonNode> makeObject() {
    return std::make_shared<JsonNode>(JsonNode::Type::Object);
}

std::shared_ptr<JsonNode> makeNumber(double value) {
    auto node = std::make_shared<JsonNode>(JsonNode::Type::Number);
    node->numberValue = value;
    return node;
}

std::shared_ptr<JsonNode> makeNull() {
    return std::make_shared<JsonNode>(JsonNode::Type::Null);
}

void setProp(const std::shared_ptr<JsonNode>& obj, const std::string& key,
             const std::shared_ptr<JsonNode>& value) {
    if (!obj || obj->type != JsonNode::Type::Object) return;
    obj->objectProperties.emplace_back(key, value);
}

// Takes the first event of the given method that was not taken yet.
bool takeEvent(const std::string& method, int timeoutMs, PageEvent& out) {
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::milliseconds(timeoutMs);
    while (true) {
        {
            std::lock_guard<std::mutex> lock(g_eventsMutex);
            for (auto it = g_events.begin(); it != g_events.end(); ++it) {
                if (it->method != method) continue;
                out = *it;
                g_events.erase(it);
                return true;
            }
        }
        if (std::chrono::steady_clock::now() >= deadline) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

// Sends one request of the protocol.
bool send(PipeClient& client, int reqId, int proxyId, const std::string& method,
          const std::string& argsJson) {
    const std::string request = "{\"type\":\"request\",\"reqId\":" + std::to_string(reqId) +
                                ",\"proxyId\":" + std::to_string(proxyId) +
                                ",\"method\":\"" + method + "\"" +
                                ",\"args\":" + argsJson + "}";
    return client.sendLine(request);
}

// The answer of the page: the number of the pressed button, or the answer
// of a message that was closed without one.
void answerMessage(IPCClient& ipc, double reqId, int index, bool withIndex) {
    auto params = makeObject();
    setProp(params, "reqId", makeNumber(reqId));
    if (withIndex) {
        setProp(params, "index", makeNumber(index));
    }
    ipc.sendLocalRequest("window/answerMessage", params);
}

// The number of the result of a reply, or -1 when the result was empty.
double resultNumber(const std::shared_ptr<JsonNode>& frame) {
    if (!frame) return -1;
    auto res = frame->get("res");
    if (!res || res->type != JsonNode::Type::Number) return -1;
    return res->numberValue;
}

// The result of a reply was the empty answer: the message was closed.
bool resultEmpty(const std::shared_ptr<JsonNode>& frame) {
    if (!frame) return false;
    auto res = frame->get("res");
    return !res || res->type == JsonNode::Type::Null;
}

// The number of a message of an event.
double eventNumber(const PageEvent& event, const char* name) {
    if (!event.params || event.params->type != JsonNode::Type::Object) return -1;
    auto value = event.params->get(name);
    if (!value || value->type != JsonNode::Type::Number) return -1;
    return value->numberValue;
}

// The text of a field of an event.
std::string eventText(const PageEvent& event, const char* name) {
    if (!event.params || event.params->type != JsonNode::Type::Object) return "";
    auto value = event.params->get(name);
    if (!value || value->type != JsonNode::Type::String) return "";
    return std::string(value->stringValue.data(), value->stringValue.length());
}

} // namespace

int main() {
    std::cout << "[MessageTest] A message of an extension must wait for the"
                 " answer of the user.\n\n";

    const std::string pipeName = "vrutti_test_message_" +
                                 std::to_string(vrutti::tests::processId());

    IPCClient ipc(pipeName);
    ipc.start();

    // The page of the editor: the core tells it about the message, and it
    // answers with the button of the user.
    ipc.setOnEvent([](const std::string& method,
                      const std::shared_ptr<JsonNode>& params) {
        std::lock_guard<std::mutex> lock(g_eventsMutex);
        g_events.push_back({method, params});
    });

    VSCodeProtocol protocol(&ipc);
    protocol.initialize();

    PipeClient client;
    if (!client.connect(pipeName, 5000)) {
        std::cerr << "  [FAIL] could not connect to the test pipe\n";
        return 1;
    }

    int nextReqId = 9000;
    auto nextId = [&]() { return nextReqId++; };

    // --- 1. the words and the buttons of the message reach the page ---------
    {
        send(client, nextId(), proxy::Main::MainThreadMessageService, "$showMessage",
             "[2,\"Pick one of the two\",{},"
             "[{\"title\":\"One\",\"isCloseAffordance\":false,\"handle\":0},"
             "{\"title\":\"Two\",\"isCloseAffordance\":false,\"handle\":1}]]");

        PageEvent event;
        check(takeEvent("window/showMessage", 5000, event),
              "the event of the message reached the page");
        check(eventText(event, "message") == "Pick one of the two",
              "the words of the message are the words of the extension (got '" +
              eventText(event, "message") + "')");
        check(eventNumber(event, "severity") == 2,
              "the severity of the message is the one of the extension");
        check(eventNumber(event, "reqId") >= 0,
              "the message carries the number that the answer needs");
    }

    // --- 2. the pressed button comes back as the answer ----------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadMessageService, "$showMessage",
             "[3,\"Pick one\",{},"
             "[{\"title\":\"One\",\"isCloseAffordance\":false,\"handle\":0},"
             "{\"title\":\"Two\",\"isCloseAffordance\":false,\"handle\":1}]]");

        PageEvent event;
        if (!takeEvent("window/showMessage", 5000, event)) {
            check(false, "the second message reached the page");
        } else {
            const double coreReqId = eventNumber(event, "reqId");
            answerMessage(ipc, coreReqId, 1, true);

            // The answer of the page travels to the host as the reply of
            // the call: the number of the pressed button.
            auto frame = vrutti::tests::awaitReply(client, reqId, 5000);
            check(frame != nullptr, "the call of the message was answered");
            check(resultNumber(frame) == 1,
                  "the answer says which button was pressed (got " +
                  std::to_string(resultNumber(frame)) + ")");
        }
    }

    // --- 3. a message that was closed answers with nothing -------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadMessageService, "$showMessage",
             "[3,\"Close me without a choice\",{},"
             "[{\"title\":\"One\",\"isCloseAffordance\":false,\"handle\":0}]]");

        PageEvent event;
        if (!takeEvent("window/showMessage", 5000, event)) {
            check(false, "the third message reached the page");
        } else {
            const double coreReqId = eventNumber(event, "reqId");
            answerMessage(ipc, coreReqId, 0, false);

            auto frame = vrutti::tests::awaitReply(client, reqId, 5000);
            check(frame != nullptr, "the call of the closed message was answered");
            check(resultEmpty(frame),
                  "a message that was closed answers with nothing");
        }
    }

    // --- 4. a message without buttons is answered at once --------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadMessageService, "$showMessage",
             "[3,\"No buttons here\",{},[]]");

        PageEvent event;
        if (!takeEvent("window/showMessage", 5000, event)) {
            check(false, "the message without buttons reached the page");
        } else {
            // The page closes it without an answer of a button: the toast
            // goes away by itself, and the answer of the call says nothing
            // was chosen. The page of the test answers the same way.
            answerMessage(ipc, eventNumber(event, "reqId"), 0, false);
            auto frame = vrutti::tests::awaitReply(client, reqId, 5000);
            check(frame != nullptr, "the call of the message without buttons was answered");
            check(resultEmpty(frame), "the message without buttons answers with nothing");
        }
    }

    if (g_failures == 0) {
        std::cout << "\n[MessageTest] OK\n";
        return 0;
    }
    std::cerr << "\n[MessageTest] " << g_failures << " check(s) failed\n";
    return 1;
}
