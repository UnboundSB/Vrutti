#pragma once

#include <functional>
#include <map>
#include <memory>
#include <string>

#include "core/utils/Json.h"

namespace vrutti::core::webviews {

    // -------------------------------------------------------------------------
    // The webviews of the extensions.
    //
    // A webview is a small page that an extension shows inside of the editor:
    // a view of the sidebar, a tab of the panel, a preview of a file. The
    // extension writes the words of the page, and the core gives them to the
    // page of the editor, which draws them in a frame of its own.
    //
    // This is the one place that knows how a webview is put together: the
    // view that the extension gives, the words of the page and the messages
    // that go both ways. Every kind of webview goes through it -- a view of
    // the sidebar and a tab of the panel alike -- so that an extension
    // works the same way in every place of the editor.
    //
    // The shape of the talk is the one of the upstream workbench:
    //
    //   the extension  ->  $registerWebviewViewProvider  ->  the core
    //   the page       ->  webviewView/resolve            ->  the core
    //   the core       ->  $resolveWebviewView            ->  the extension
    //   the extension  ->  $setHtml                       ->  the core
    //   the core       ->  webview/setHtml                ->  the page
    // -------------------------------------------------------------------------
    class WebviewService {
    public:
        // How the service asks the extension host for something.
        //
        // The call may be cancelled: the host then tells the extension that
        // the webview is not wanted any more.
        struct HostCall {
            std::function<void(const std::shared_ptr<vrutti::core::utils::JsonNode>&)> onResolve;
            std::function<void(const std::string&, const std::string&)> onReject;
            bool usesCancellation = false;
        };
        using SendToHost = std::function<void(const std::string& shape,
                                              const std::string& method,
                                              const std::shared_ptr<vrutti::core::utils::JsonNode>& args,
                                              HostCall call)>;

        // How the service tells the page of the editor something.
        using EmitToPage = std::function<void(const std::string& method,
                                              const std::shared_ptr<vrutti::core::utils::JsonNode>& params)>;

        // How the service asks which extension gives a view.
        //
        // The extension that gives a view may not be awake yet: it is the
        // manifest of the extension that says which view it gives.
        using OwnerOfView = std::function<std::string(const std::string& viewType)>;

        // How the service wakes an extension up.
        //
        // The callback says whether the extension is awake now.
        using ActivateExtension = std::function<void(const std::string& event,
                                                      std::function<void(bool)> onDone)>;

        WebviewService(SendToHost sendToHost,
                       EmitToPage emitToPage,
                       OwnerOfView ownerOfView,
                       ActivateExtension activateExtension);

        // --- the views that the extensions give ----------------------------------

        // The extension that gives the view.
        //
        // The name of the view is the name the extension gave to it, and it
        // is the name the page asks for.
        void registerViewProvider(const std::string& viewType,
                                  const std::string& extensionId);
        void unregisterViewProvider(const std::string& viewType);

        // Whether an extension gives this view.
        bool hasViewProvider(const std::string& viewType) const;

        // The name of the extension that gives the view.
        std::string ownerOfView(const std::string& viewType) const;

        // The title, the description and the badge of a view.
        void setViewTitle(const std::string& handle, const std::string& title);
        void setViewDescription(const std::string& handle, const std::string& description);
        void setViewBadge(const std::string& handle,
                          const std::shared_ptr<vrutti::core::utils::JsonNode>& badge);
        void showView(const std::string& handle, bool preserveFocus);

        // --- the words of a webview ----------------------------------------------

        // The words of the page, as the extension wrote them.
        void setHtml(const std::string& handle, const std::string& html);

        // The options of the webview: what the page is allowed to do.
        void setOptions(const std::string& handle,
                        const std::shared_ptr<vrutti::core::utils::JsonNode>& options);

        // A message of the extension for the page.
        void postMessage(const std::string& handle, const std::string& message);

        // --- the page asks for a view ---------------------------------------------

        // The page names the view and the name it knows it by.
        //
        // The service asks the extension host for the words of the view. A
        // view that no extension gives is not an error: the page is told
        // that there is nothing behind the view, and the rest of the editor
        // carries on.
        void resolveView(const std::string& viewType, const std::string& pageId);

        // The page sends a message of the webview to the extension.
        void receiveMessage(const std::string& pageId,
                            const std::shared_ptr<vrutti::core::utils::JsonNode>& message);

        // The name that the host knows the view of the page by.
        std::string handleOfPage(const std::string& pageId) const;

        // Whether the service knows this view of the page.
        bool knowsPage(const std::string& pageId) const;

        // The words that are shown when a view has no extension behind it.
        static std::string emptyViewHtml(const std::string& viewType);

        // The words that are shown when the extension could not give the
        // words of the view.
        static std::string failedViewHtml(const std::string& viewType);

    private:
        // The name that the host knows the page by.
        std::string handleFor(const std::string& pageId) const;
        std::string pageFor(const std::string& handle) const;

        // Tells the page the words of a view of the page.
        void sendHtml(const std::string& pageId, const std::string& html);

        SendToHost m_sendToHost;
        EmitToPage m_emitToPage;
        OwnerOfView m_ownerOfView;
        ActivateExtension m_activateExtension;

        // The extensions that give the views, by the name of the view.
        std::map<std::string, std::string> m_viewProviders;

        // The views that are open, by the name the page knows them by and by
        // the name the host knows them by.
        std::map<std::string, std::string> m_pageToHandle;
        std::map<std::string, std::string> m_handleToPage;

        // The number that gives every view its own name.
        int m_nextHandle = 1;

        // The views whose extension has been asked to wake up.
        //
        // A view is only asked for once: an extension that does not give
        // the view is not asked again and again.
        std::map<std::string, bool> m_activationTried;
    };

} // namespace vrutti::core::webviews
