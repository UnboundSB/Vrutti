// -----------------------------------------------------------------------------
// The views of the extensions.
//
// An extension may give a view of the sidebar with a page of its own. The
// page of the editor asks the core for the view, the core asks the extension
// for the words of the page, and the words go back to the page.
//
// The test checks the rules of the views:
//
//   * a view that no extension gives is not an error: the page is told that
//     there is nothing behind the view,
//   * a view that an extension gives is asked for, with the name of the view
//     and with a name of its own,
//   * the words of the extension reach the page,
//   * a message of the page reaches the extension,
//   * an extension that is not awake yet is woken up with the event of the
//     view, and the view is asked for again afterwards.
// -----------------------------------------------------------------------------

#include "../../core/webviews/WebviewService.h"

#include <iostream>
#include <string>
#include <vector>

using vrutti::core::utils::JsonNode;
using vrutti::core::webviews::WebviewService;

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

    // A call that the core made to the extension host.
    struct HostCall {
        std::string shape;
        std::string method;
        std::shared_ptr<JsonNode> args;
    };

    // A thing that the core told to the page.
    struct PageEvent {
        std::string method;
        std::shared_ptr<JsonNode> params;
    };

    // The text of a field of an object.
    std::string textOf(const std::shared_ptr<JsonNode>& node, const std::string& key) {
        if (!node || node->type != JsonNode::Type::Object) return "";
        auto value = node->get(key);
        if (!value || value->type != JsonNode::Type::String) return "";
        return std::string(value->stringValue.data(), value->stringValue.length());
    }

    // The words of a text.
    std::string stringOf(const std::shared_ptr<JsonNode>& node) {
        if (!node || node->type != JsonNode::Type::String) return "";
        return std::string(node->stringValue.data(), node->stringValue.length());
    }

} // namespace

int main() {
    std::cout << "[WebviewServiceTest] The views of the extensions.\n\n";

    std::vector<HostCall> hostCalls;
    std::vector<PageEvent> pageEvents;
    std::vector<std::string> activationEvents;
    std::string ownerOfView = "";
    bool awake = true;

    // What an extension does when it wakes up: it gives the view.
    std::function<void()> onWake;

    WebviewService service(
        [&hostCalls](const std::string& shape, const std::string& method,
                     const std::shared_ptr<JsonNode>& args,
                     WebviewService::HostCall call) {
            HostCall made;
            made.shape = shape;
            made.method = method;
            made.args = args;
            hostCalls.push_back(made);
            if (call.onResolve) call.onResolve(nullptr);
        },
        [&pageEvents](const std::string& method, const std::shared_ptr<JsonNode>& params) {
            pageEvents.push_back({ method, params });
        },
        [&ownerOfView](const std::string&) { return ownerOfView; },
        [&activationEvents, &awake, &onWake](const std::string& event,
                                             std::function<void(bool)> onDone) {
            activationEvents.push_back(event);
            if (awake && onWake) onWake();
            if (onDone) onDone(awake);
        });

    // --- a view that no extension gives ---------------------------------------
    {
        pageEvents.clear();
        service.resolveView("nothing.gives.this", "page-1");

        check(pageEvents.size() == 1,
              "the page is told something about the view that no extension gives");
        check(pageEvents.size() == 1 && pageEvents[0].method == "webview/setHtml",
              "the words of the view are given to the page");
        const std::string html =
            pageEvents.size() == 1 ? textOf(pageEvents[0].params, "html") : "";
        check(html.find("Nothing behind this view") != std::string::npos,
              "the page says that there is nothing behind the view");
        check(hostCalls.empty(), "the host is not asked for a view that no extension gives");
    }

    // --- a view that an extension gives ---------------------------------------
    std::string handle;
    {
        hostCalls.clear();
        pageEvents.clear();
        service.registerViewProvider("studio.preview", "derekhoang.live-wallpaper-studio");
        check(service.hasViewProvider("studio.preview"),
              "the core knows that an extension gives the view");
        check(service.ownerOfView("studio.preview") == "derekhoang.live-wallpaper-studio",
              "the core knows which extension gives the view");

        service.resolveView("studio.preview", "page-2");

        check(hostCalls.size() == 1, "the host is asked for the words of the view");
        check(hostCalls.size() == 1 && hostCalls[0].method == "$resolveWebviewView",
              "the host is asked with the call of the workbench");
        check(hostCalls.size() == 1 && hostCalls[0].shape == "ExtHostWebviewViews",
              "the host is asked on the actor of the views");

        // The name of the view and a name of its own.
        const auto& args = hostCalls.size() == 1 ? hostCalls[0].args : nullptr;
        check(args && args->type == JsonNode::Type::Array && args->arrayElements.size() >= 2,
              "the call carries the name of the view");
        const std::string viewType =
            args && args->type == JsonNode::Type::Array && args->arrayElements.size() >= 2
                ? stringOf(args->arrayElements[1])
                : "";
        check(viewType == "studio.preview", "the call carries the name of the view");

        handle = service.handleOfPage("page-2");
        check(!handle.empty(), "the page has a name of its own for the host");
    }

    // --- the words of the extension -------------------------------------------
    {
        pageEvents.clear();
        service.setHtml(handle, "<b>the words of the extension</b>");

        check(pageEvents.size() == 1, "the words of the extension reach the page");
        check(pageEvents.size() == 1 && pageEvents[0].method == "webview/setHtml",
              "the words of the extension are given as the words of a page");
        const std::string html =
            pageEvents.size() == 1 ? textOf(pageEvents[0].params, "html") : "";
        check(html == "<b>the words of the extension</b>",
              "the words of the extension are the words of the page");
        check(pageEvents.size() == 1 && textOf(pageEvents[0].params, "id") == "page-2",
              "the words go to the page that asked for the view");
    }

    // --- a message of the page ------------------------------------------------
    {
        hostCalls.clear();
        auto message = std::make_shared<JsonNode>(JsonNode::Type::Object);
        message->objectProperties.emplace_back(
            "value", vrutti::core::utils::makeJsonString("hello"));
        service.receiveMessage("page-2", message);

        check(hostCalls.size() == 1, "the message of the page reaches the host");
        check(hostCalls.size() == 1 && hostCalls[0].method == "$onMessage",
              "the message of the page is carried with the call of the workbench");
        check(hostCalls.size() == 1 && hostCalls[0].shape == "ExtHostWebviews",
              "the message of the page goes to the actor of the words");

        const auto& args = hostCalls.size() == 1 ? hostCalls[0].args : nullptr;
        check(args && args->type == JsonNode::Type::Array && args->arrayElements.size() >= 2,
              "the call carries the name of the view and the message");
        if (args && args->type == JsonNode::Type::Array && args->arrayElements.size() >= 2) {
            const std::string text = stringOf(args->arrayElements[1]);
            check(text.find("hello") != std::string::npos,
                  "the message of the page is carried as a text of JSON (got: " + text + ")");
        }
    }

    // --- an extension that is not awake yet -----------------------------------
    {
        hostCalls.clear();
        pageEvents.clear();
        activationEvents.clear();
        ownerOfView = "derekhoang.live-wallpaper-studio";
        awake = true;

        // The view is asked for before the extension is awake: the extension
        // is woken up with the event of the view, it gives the view, and the
        // view is asked for again afterwards.
        service.unregisterViewProvider("studio.preview");
        onWake = [&service]() {
            service.registerViewProvider("studio.preview",
                                         "derekhoang.live-wallpaper-studio");
        };

        service.resolveView("studio.preview", "page-3");

        check(activationEvents.size() == 1, "the extension is woken up for the view");
        check(activationEvents.size() == 1 &&
                  activationEvents[0] == "onView:studio.preview",
              "the extension is woken up with the event of the view (got: " +
                  (activationEvents.empty() ? "" : activationEvents[0]) + ")");
        check(pageEvents.empty(), "the page is not given empty words while the extension wakes up");
        check(hostCalls.size() == 1 && hostCalls[0].method == "$resolveWebviewView",
              "the view is asked for again once the extension is awake");

        onWake = nullptr;
    }

    // --- an extension that cannot be woken up ---------------------------------
    {
        pageEvents.clear();
        activationEvents.clear();
        awake = false;
        ownerOfView = "derekhoang.live-wallpaper-studio";

        // A view that no extension gives yet, and an extension that cannot
        // be woken up: the page is told that there is nothing behind the
        // view, and the rest of the editor carries on.
        service.resolveView("studio.asleep", "page-4");

        check(activationEvents.size() == 1, "the extension is woken up for the view");
        check(pageEvents.size() == 1, "the page is told something when the extension stays asleep");
        const std::string html =
            pageEvents.size() == 1 ? textOf(pageEvents[0].params, "html") : "";
        check(html.find("Nothing behind this view") != std::string::npos,
              "the page says that there is nothing behind the view");
    }

    std::cout << "\n";
    if (g_failures > 0) {
        std::cerr << "[WebviewServiceTest] FAILED (" << g_failures << " assertion(s))\n";
        return 1;
    }
    std::cout << "[WebviewServiceTest] OK: an extension may show a view of its own\n";
    return 0;
}
