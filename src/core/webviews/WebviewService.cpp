#include "WebviewService.h"

#include "../utils/Json.h"

#include <iostream>

namespace vrutti::core::webviews {

    using vrutti::core::utils::JsonNode;
    using vrutti::core::utils::JsonParser;
    using vrutti::core::utils::JsonSerializer;

    namespace {

        // The shape of the extension host that gives the views.
        constexpr const char* EXT_HOST_WEBVIEW_VIEWS = "ExtHostWebviewViews";

        // The shape of the extension host that holds the words of the pages.
        constexpr const char* EXT_HOST_WEBVIEWS = "ExtHostWebviews";

        // The name of a view of the host.
        //
        // The host knows every view by a name of its own. The name is made
        // of the name of the view of the extension and of a number, so that
        // two views of the same name are two different views.
        std::string makeHandle(const std::string& viewType, int number) {
            return viewType + "#" + std::to_string(number);
        }

        // The text of a field of an object.
        std::string stringOf(const std::shared_ptr<JsonNode>& node,
                             const std::string& key) {
            if (!node || node->type != JsonNode::Type::Object) return "";
            auto value = node->get(key);
            if (!value || value->type != JsonNode::Type::String) return "";
            return std::string(value->stringValue);
        }

        // A small page that says what is wrong, in the colours of the
        // editor.
        std::string noticeHtml(const std::string& title, const std::string& text) {
            std::string out;
            out += "<!DOCTYPE html><html><head><meta charset=\"utf-8\">";
            out += "<style>body{font-family:system-ui,sans-serif;color:#cccccc;";
            out += "background:transparent;padding:12px;font-size:12px;line-height:1.5;}";
            out += "h1{font-size:12px;font-weight:600;margin:0 0 6px 0;}</style>";
            out += "</head><body>";
            out += "<h1>" + JsonSerializer::escapeString(title) + "</h1>";
            out += "<div>" + JsonSerializer::escapeString(text) + "</div>";
            out += "</body></html>";
            return out;
        }

    } // namespace

    WebviewService::WebviewService(SendToHost sendToHost,
                                   EmitToPage emitToPage,
                                   OwnerOfView ownerOfView,
                                   ActivateExtension activateExtension)
        : m_sendToHost(std::move(sendToHost)),
          m_emitToPage(std::move(emitToPage)),
          m_ownerOfView(std::move(ownerOfView)),
          m_activateExtension(std::move(activateExtension)) {
    }

    void WebviewService::registerViewProvider(const std::string& viewType,
                                              const std::string& extensionId) {
        if (viewType.empty()) return;
        m_viewProviders[viewType] = extensionId;
    }

    void WebviewService::unregisterViewProvider(const std::string& viewType) {
        m_viewProviders.erase(viewType);
    }

    bool WebviewService::hasViewProvider(const std::string& viewType) const {
        return m_viewProviders.find(viewType) != m_viewProviders.end();
    }

    std::string WebviewService::ownerOfView(const std::string& viewType) const {
        const auto found = m_viewProviders.find(viewType);
        if (found == m_viewProviders.end()) return "";
        return found->second;
    }

    void WebviewService::setViewTitle(const std::string& handle, const std::string& title) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back("title", vrutti::core::utils::makeJsonString(title));
        m_emitToPage("webviewView/title", params);
    }

    void WebviewService::setViewDescription(const std::string& handle,
                                            const std::string& description) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back("description",
                                               vrutti::core::utils::makeJsonString(description));
        m_emitToPage("webviewView/description", params);
    }

    void WebviewService::setViewBadge(const std::string& handle,
                                      const std::shared_ptr<JsonNode>& badge) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back(
            "badge", badge ? badge : std::make_shared<JsonNode>(JsonNode::Type::Null));
        m_emitToPage("webviewView/badge", params);
    }

    void WebviewService::showView(const std::string& handle, bool preserveFocus) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back("preserveFocus",
                                               vrutti::core::utils::makeJsonString(
                                                   preserveFocus ? "true" : "false"));
        m_emitToPage("webviewView/show", params);
    }

    void WebviewService::setHtml(const std::string& handle, const std::string& html) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        sendHtml(pageId, html);
    }

    void WebviewService::setOptions(const std::string& handle,
                                    const std::shared_ptr<JsonNode>& options) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back(
            "options", options ? options : std::make_shared<JsonNode>(JsonNode::Type::Null));
        m_emitToPage("webview/options", params);
    }

    void WebviewService::postMessage(const std::string& handle, const std::string& message) {
        const std::string pageId = pageFor(handle);
        if (pageId.empty()) return;
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back("message",
                                               vrutti::core::utils::makeJsonString(message));
        m_emitToPage("webview/postMessage", params);
    }

    std::string WebviewService::emptyViewHtml(const std::string& viewType) {
        return noticeHtml("Nothing behind this view",
                           "The extension that gives this view (" + viewType +
                               ") is not installed, or it has not been woken up yet.");
    }

    std::string WebviewService::failedViewHtml(const std::string& viewType) {
        return noticeHtml("The view could not be opened",
                           "The extension that gives this view (" + viewType +
                               ") did not answer.");
    }

    void WebviewService::sendHtml(const std::string& pageId, const std::string& html) {
        auto params = std::make_shared<JsonNode>(JsonNode::Type::Object);
        params->objectProperties.emplace_back("id", vrutti::core::utils::makeJsonString(pageId));
        params->objectProperties.emplace_back("html", vrutti::core::utils::makeJsonString(html));
        m_emitToPage("webview/setHtml", params);
    }

    std::string WebviewService::handleFor(const std::string& pageId) const {
        const auto found = m_pageToHandle.find(pageId);
        if (found == m_pageToHandle.end()) return "";
        return found->second;
    }

    std::string WebviewService::pageFor(const std::string& handle) const {
        const auto found = m_handleToPage.find(handle);
        if (found == m_handleToPage.end()) return "";
        return found->second;
    }

    std::string WebviewService::handleOfPage(const std::string& pageId) const {
        return handleFor(pageId);
    }

    bool WebviewService::knowsPage(const std::string& pageId) const {
        return m_pageToHandle.find(pageId) != m_pageToHandle.end();
    }

    void WebviewService::resolveView(const std::string& viewType,
                                     const std::string& pageId) {
        if (viewType.empty() || pageId.empty()) return;

        // The page may ask again for a view it already has: the words of the
        // view are asked for only once.
        if (knowsPage(pageId)) return;

        // A view that no extension gives is not an error. The page is told
        // that there is nothing behind the view, and the rest of the editor
        // carries on.
        if (!hasViewProvider(viewType)) {
            // The extension that gives this view may simply not be awake
            // yet: it is woken up with the event of the view, the way the
            // editor does it, and the view is asked for again afterwards.
            const bool alreadyTried = m_activationTried.find(viewType) !=
                                      m_activationTried.end();
            const std::string owner = m_ownerOfView ? m_ownerOfView(viewType) : "";
            if (!owner.empty() && !alreadyTried && m_activateExtension) {
                m_activationTried[viewType] = true;
                m_activateExtension("onView:" + viewType, [this, viewType, pageId](bool awake) {
                    if (!awake) {
                        sendHtml(pageId, emptyViewHtml(viewType));
                        return;
                    }
                    resolveView(viewType, pageId);
                });
                return;
            }

            sendHtml(pageId, emptyViewHtml(viewType));
            return;
        }

        const std::string handle = makeHandle(viewType, m_nextHandle++);
        m_pageToHandle[pageId] = handle;
        m_handleToPage[handle] = pageId;

        // The host is asked for the words of the view.
        //
        // The call may be cancelled: the host then tells the extension that
        // the view is not wanted any more, and the extension may stop its
        // work.
        auto args = std::make_shared<JsonNode>(JsonNode::Type::Array);
        args->arrayElements.push_back(vrutti::core::utils::makeJsonString(handle));
        args->arrayElements.push_back(vrutti::core::utils::makeJsonString(viewType));
        args->arrayElements.push_back(vrutti::core::utils::makeJsonString(""));
        args->arrayElements.push_back(std::make_shared<JsonNode>(JsonNode::Type::Null));

        HostCall call;
        call.usesCancellation = true;
        call.onResolve = [](const std::shared_ptr<JsonNode>&) {
            // The words of the view come on their own, in `$setHtml`.
        };
        call.onReject = [this, handle, viewType](const std::string& message,
                                                  const std::string&) {
            const std::string pageId = pageFor(handle);
            if (pageId.empty()) return;
            std::cerr << "[Webview] The view '" << viewType
                      << "' could not be opened: " << message << "\n";
            sendHtml(pageId, failedViewHtml(viewType));
        };

        m_sendToHost(EXT_HOST_WEBVIEW_VIEWS, "$resolveWebviewView", args, call);
    }

    void WebviewService::receiveMessage(const std::string& pageId,
                                        const std::shared_ptr<JsonNode>& message) {
        const std::string handle = handleFor(pageId);
        if (handle.empty()) return;

        // The host wants the message as a text of JSON: that is the shape
        // the extension gets it in.
        const std::string text = JsonSerializer::stringify(message, 0, false);

        auto args = std::make_shared<JsonNode>(JsonNode::Type::Array);
        args->arrayElements.push_back(vrutti::core::utils::makeJsonString(handle));
        args->arrayElements.push_back(vrutti::core::utils::makeJsonString(text));

        // The buffers of the message: there are none, because the page
        // cannot send anything but text.
        auto buffers = std::make_shared<JsonNode>(JsonNode::Type::Object);
        buffers->objectProperties.emplace_back(
            "value", std::make_shared<JsonNode>(JsonNode::Type::Array));

        args->arrayElements.push_back(buffers);

        HostCall call;
        m_sendToHost(EXT_HOST_WEBVIEWS, "$onMessage", args, call);
    }

} // namespace vrutti::core::webviews
