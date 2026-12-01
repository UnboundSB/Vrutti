// -----------------------------------------------------------------------------
// QuickInputTest -- proves that an extension can ask the user a question.
//
//     vscode.window.showQuickPick(items)   -> MainThreadQuickOpen.$show
//     vscode.window.showInputBox(options)  -> MainThreadQuickOpen.$input
//
// The core cannot show a picker itself: the page of the editor is what the
// user sees. The core therefore asks the page and waits for the answer of the
// page, and the extension waits for the answer of the core.
//
// The test plays both parts. It is the extension host on one side of the pipe
// -- it sends the calls of the protocol -- and it is the page of the editor on
// the other: it takes the events that the core sends to the page, and it
// sends the answer of the user back to the core.
//
// The test drives the *real* router over the *real* named pipe, so it covers
// the frame that actually reaches an extension.
// -----------------------------------------------------------------------------

#include "../../core/ipc/IPCClient.h"
#include "../../core/ipc/QuickInputService.h"
#include "../../core/ipc/VSCodeProtocol.h"
#include "../../core/ipc/VsCodeProxyIds.generated.h"
#include "ExtHostPipeClient.h"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using vrutti::core::ipc::IPCClient;
using vrutti::core::ipc::QuickInputService;
using vrutti::core::ipc::VSCodeProtocol;
using vrutti::core::utils::JsonNode;
using vrutti::core::utils::JsonParser;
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

// --- the JSON of the test ----------------------------------------------------

std::shared_ptr<JsonNode> makeObject() {
    return std::make_shared<JsonNode>(JsonNode::Type::Object);
}

std::shared_ptr<JsonNode> makeNumber(double value) {
    auto node = std::make_shared<JsonNode>(JsonNode::Type::Number);
    node->numberValue = value;
    return node;
}

std::shared_ptr<JsonNode> makeString(std::string value) {
    return vrutti::core::utils::makeJsonString(std::move(value));
}

void setProp(const std::shared_ptr<JsonNode>& obj, const std::string& key,
             const std::shared_ptr<JsonNode>& value) {
    if (!obj || obj->type != JsonNode::Type::Object) return;
    obj->objectProperties.emplace_back(key, value);
}

// --- the events that the core sent to the page -------------------------------

struct PageEvent {
    std::string method;
    std::shared_ptr<JsonNode> params;
};

std::mutex g_eventsMutex;
std::vector<PageEvent> g_events;

// Takes the first event of the given method that was not taken yet.
bool takeEvent(const std::string& method, int timeoutMs, PageEvent& out) {
    const uint64_t deadline = vrutti::tests::tickCount() +
                              static_cast<uint64_t>(timeoutMs);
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
        if (vrutti::tests::tickCount() >= deadline) return false;
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

// The number of the events of the given method that were not taken yet.
size_t countEvents(const std::string& method) {
    std::lock_guard<std::mutex> lock(g_eventsMutex);
    size_t count = 0;
    for (const auto& event : g_events) {
        if (event.method == method) count++;
    }
    return count;
}

// --- the calls of the extension host -----------------------------------------

// Sends one request of the protocol.
bool send(PipeClient& client, int reqId, int proxyId, const std::string& method,
          const std::string& argsJson) {
    const std::string request = "{\"type\":\"request\",\"reqId\":" + std::to_string(reqId) +
                                ",\"proxyId\":" + std::to_string(proxyId) +
                                ",\"method\":\"" + method + "\"" +
                                ",\"args\":" + argsJson + "}";
    return client.sendLine(request);
}

// --- the answer of the user --------------------------------------------------

// The page says that the user chose the thing of the given number.
void answerPicked(IPCClient& ipc, int id, int index) {
    auto params = makeObject();
    setProp(params, "id", makeNumber(id));
    setProp(params, "picked", makeNumber(index));
    ipc.sendLocalRequest("quickinput/answer", params);
}

// The page says that the user chose several things.
void answerPickedMany(IPCClient& ipc, int id, const std::vector<int>& indexes) {
    auto params = makeObject();
    setProp(params, "id", makeNumber(id));
    auto many = std::make_shared<JsonNode>(JsonNode::Type::Array);
    for (int index : indexes) {
        many->arrayElements.push_back(makeNumber(index));
    }
    setProp(params, "picked", many);
    ipc.sendLocalRequest("quickinput/answer", params);
}

// The page says that the user closed the picker without choosing anything.
void answerCancelled(IPCClient& ipc, int id) {
    auto params = makeObject();
    setProp(params, "id", makeNumber(id));
    setProp(params, "cancelled", std::make_shared<JsonNode>(JsonNode::Type::Boolean));
    ipc.sendLocalRequest("quickinput/answer", params);
}

// The page says what the user wrote in the box.
void answerText(IPCClient& ipc, int id, const std::string& text) {
    auto params = makeObject();
    setProp(params, "id", makeNumber(id));
    setProp(params, "text", makeString(text));
    ipc.sendLocalRequest("quickinput/answer", params);
}

// The number of the result of a reply.
double resultNumber(const std::shared_ptr<JsonNode>& frame) {
    if (!frame) return -1;
    auto res = frame->get("res");
    if (!res || res->type != JsonNode::Type::Number) return -1;
    return res->numberValue;
}

// The text of the result of a reply.
std::string resultText(const std::shared_ptr<JsonNode>& frame) {
    if (!frame) return "";
    auto res = frame->get("res");
    if (!res || res->type != JsonNode::Type::String) return "";
    return std::string(res->stringValue.data(), res->stringValue.length());
}

// The number of the picker of an event.
int eventId(const PageEvent& event) {
    if (!event.params || event.params->type != JsonNode::Type::Object) return -1;
    auto id = event.params->get("id");
    if (!id || id->type != JsonNode::Type::Number) return -1;
    return static_cast<int>(id->numberValue);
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
    std::cout << "[QuickInputTest] An extension must be able to ask the user a"
                 " question.\n\n";

    const std::string pipeName = "vrutti_test_quickinput_" +
                                 std::to_string(vrutti::tests::processId());

    IPCClient ipc(pipeName);
    ipc.start();

    // The page of the editor: the core tells it about the picker, and it
    // answers with the choice of the user.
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

    int nextReqId = 7000;
    auto nextId = [&]() { return nextReqId++; };

    // --- 1. the quick pick ----------------------------------------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadQuickOpen, "$show",
             "[1,{\"placeHolder\":\"pick one\",\"title\":\"Pick\"},0]");

        // The core cannot answer before the user has chosen: the extension
        // waits for the answer of the user.
        check(vrutti::tests::awaitReply(client, reqId, 300) == nullptr,
              "the quick pick is not answered before the user chooses");

        PageEvent shown;
        check(takeEvent("quickinput/show", 3000, shown),
              "the core asked the page to show the quick pick");
        check(eventText(shown, "kind") == "pick",
              "the page was asked for a quick pick (got '" + eventText(shown, "kind") + "')");
        check(eventText(shown, "placeHolder") == "pick one",
              "the page was told the words of the box (got '" +
              eventText(shown, "placeHolder") + "')");
        check(eventId(shown) > 0, "the picker has a number of its own");

        // The list of the things comes after the picker: the host sends the
        // picker first and the list when the extension has the list.
        const int itemsReqId = nextId();
        send(client, itemsReqId, proxy::Main::MainThreadQuickOpen, "$setItems",
             "[1,[{\"label\":\"one\",\"handle\":0},{\"label\":\"two\",\"handle\":1}]]");
        auto itemsReply = vrutti::tests::awaitReply(client, itemsReqId, 3000);
        check(itemsReply != nullptr, "the call of the list of the things was answered");

        PageEvent items;
        check(takeEvent("quickinput/items", 3000, items),
              "the core sent the list of the things to the page");
        check(items.params && items.params->type == JsonNode::Type::Object &&
              items.params->get("items") &&
              items.params->get("items")->type == JsonNode::Type::Array &&
              items.params->get("items")->arrayElements.size() == 2,
              "the list of the things has the two things of the extension");

        // The user chooses the second thing.
        answerPicked(ipc, eventId(shown), 1);

        auto reply = vrutti::tests::awaitReply(client, reqId, 3000);
        check(reply != nullptr, "the quick pick was answered");
        check(vrutti::tests::frameType(reply) == "reply",
              "the quick pick was answered with a reply, not an error (got " +
              vrutti::tests::frameType(reply) + ")");
        check(vrutti::tests::resultKind(reply) == "number",
              "the answer of the quick pick is the number of the thing (got " +
              vrutti::tests::resultKind(reply) + ")");
        check(resultNumber(reply) == 1,
              "the answer carries the number of the thing that was chosen");
    }

    // --- 2. the user chooses nothing ------------------------------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadQuickOpen, "$show", "[2,{},0]");

        PageEvent shown;
        check(takeEvent("quickinput/show", 3000, shown),
              "the core asked the page for the second quick pick");
        answerCancelled(ipc, eventId(shown));

        auto reply = vrutti::tests::awaitReply(client, reqId, 3000);
        check(reply != nullptr, "the quick pick that was closed was answered");
        // The answer of a picker that was closed is `undefined` and not
        // `null`: the extension tells the two apart.
        check(vrutti::tests::resultKind(reply) == "<missing>",
              "the answer of a picker that was closed is nothing at all (got " +
              vrutti::tests::resultKind(reply) + ")");
    }

    // --- 3. more than one thing at the same time ------------------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadQuickOpen, "$show",
             "[3,{\"canPickMany\":true},0]");

        PageEvent shown;
        check(takeEvent("quickinput/show", 3000, shown),
              "the core asked the page for the quick pick of many things");
        answerPickedMany(ipc, eventId(shown), {0, 2});

        auto reply = vrutti::tests::awaitReply(client, reqId, 3000);
        check(reply != nullptr, "the quick pick of many things was answered");
        check(vrutti::tests::resultKind(reply) == "array",
              "the answer of a quick pick of many things is a list (got " +
              vrutti::tests::resultKind(reply) + ")");
        auto res = reply ? reply->get("res") : nullptr;
        check(res && res->type == JsonNode::Type::Array &&
              res->arrayElements.size() == 2,
              "the answer carries the two things that were chosen");
    }

    // --- 4. the box in which something is written ------------------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadQuickOpen, "$input",
             "[{\"placeHolder\":\"your name\"},false,0]");

        PageEvent shown;
        check(takeEvent("quickinput/show", 3000, shown),
              "the core asked the page to show the box");
        check(eventText(shown, "kind") == "input",
              "the page was asked for a box, not for a quick pick (got '" +
              eventText(shown, "kind") + "')");
        check(eventText(shown, "placeHolder") == "your name",
              "the page was told the words of the box (got '" +
              eventText(shown, "placeHolder") + "')");

        answerText(ipc, eventId(shown), "the name of the user");

        auto reply = vrutti::tests::awaitReply(client, reqId, 3000);
        check(reply != nullptr, "the box was answered");
        check(vrutti::tests::resultKind(reply) == "string",
              "the answer of the box is the text of the user (got " +
              vrutti::tests::resultKind(reply) + ")");
        check(resultText(reply) == "the name of the user",
              "the answer carries the text that the user wrote");
    }

    // --- 5. the box that the user closes --------------------------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadQuickOpen, "$input", "[{},false,0]");

        PageEvent shown;
        check(takeEvent("quickinput/show", 3000, shown),
              "the core asked the page for the second box");
        answerCancelled(ipc, eventId(shown));

        auto reply = vrutti::tests::awaitReply(client, reqId, 3000);
        check(reply != nullptr, "the box that was closed was answered");
        check(vrutti::tests::resultKind(reply) == "<missing>",
              "the answer of a box that was closed is nothing at all (got " +
              vrutti::tests::resultKind(reply) + ")");
    }

    // --- 6. the error of a quick pick -----------------------------------------
    {
        const int reqId = nextId();
        send(client, reqId, proxy::Main::MainThreadQuickOpen, "$show", "[4,{},0]");

        PageEvent shown;
        check(takeEvent("quickinput/show", 3000, shown),
              "the core asked the page for the quick pick of the error");

        const int errorReqId = nextId();
        send(client, errorReqId, proxy::Main::MainThreadQuickOpen, "$setError",
             "[4,{\"message\":\"it did not work\"}]");
        auto errorReply = vrutti::tests::awaitReply(client, errorReqId, 3000);
        check(errorReply != nullptr, "the call of the error was answered");

        PageEvent error;
        check(takeEvent("quickinput/error", 3000, error),
              "the core sent the error to the page");
        check(eventText(error, "message") == "it did not work",
              "the page was told what went wrong (got '" +
              eventText(error, "message") + "')");

        answerCancelled(ipc, eventId(shown));
        check(vrutti::tests::awaitReply(client, reqId, 3000) != nullptr,
              "the quick pick of the error was answered");
    }

    // --- 7. the answer of a picker that is not there --------------------------
    {
        // The page may answer a picker that the core does not know: the
        // answer is thrown away, and nothing else happens.
        answerPicked(ipc, 9999, 0);
        check(countEvents("quickinput/show") == 0,
              "the answer of a picker that is not there does not open a picker");
    }

    client.disconnect();
    ipc.stop();

    // --- 8. the picker that nobody answers ------------------------------------
    //
    // A page that never answers -- a message that was lost, a page that was
    // closed -- would leave the extension waiting for ever. The picker is
    // therefore given up on after a time, and the answer is "nothing was
    // chosen".
    {
        std::vector<PageEvent> events;
        std::mutex mutex;
        QuickInputService service(
            [&](const std::string& method, const std::shared_ptr<JsonNode>& params) {
                std::lock_guard<std::mutex> lock(mutex);
                events.push_back({method, params});
            },
            std::chrono::milliseconds(200));

        bool answered = false;
        bool cancelled = true;
        QuickInputService::Options options;
        options.placeHolder = "pick one";
        service.showQuickPick(1, options, [&](const QuickInputService::Pick& pick) {
            answered = true;
            cancelled = pick.cancelled;
        });

        check(events.size() == 1 && events[0].method == "quickinput/show",
              "the service asked the page to show the picker");

        // The answer comes from the thread of the service.
        const uint64_t deadline = vrutti::tests::tickCount() + 3000;
        while (!answered && vrutti::tests::tickCount() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        check(answered, "the picker that nobody answered was given up on");
        check(cancelled, "the picker that nobody answered is nothing chosen");
        check(service.waiting() == 0, "the picker that was given up on is gone");
    }

    std::cout << "\n";
    if (g_failures > 0) {
        std::cerr << "[QuickInputTest] FAILED (" << g_failures << " assertion(s))\n";
        return 1;
    }
    std::cout << "[QuickInputTest] OK: an extension can ask the user a question\n";
    return 0;
}
