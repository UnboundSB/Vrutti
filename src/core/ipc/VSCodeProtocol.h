#pragma once
#include <string>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <unordered_map>
#include <vector>
#include "IPCClient.h"
#include "QuickInputService.h"
#include "core/editor/DocumentStore.h"
#include "core/extensions/ExtensionService.h"
#include "core/fs/FileService.h"
#include "core/utils/Json.h"
#include "core/webviews/WebviewService.h"

namespace vrutti::core::ipc {

using vrutti::core::utils::JsonNode;

// -----------------------------------------------------------------------------
// VSCodeProtocol -- renderer-side router for the VS Code Extension Host RPC.
//
// The Extension Host (upstream `extensionHostProcess`, Vrutti-patched to speak
// newline-delimited JSON) invokes "MainThread*" actors that live in the
// renderer. This class:
//
//   * owns the start-up handshake (init data -> workspace -> activation),
//   * dispatches inbound RPC calls to C++ handlers,
//   * ALWAYS replies -- an unanswered request leaves the calling extension
//     blocked inside `await` forever.
//
// Outbound calls (renderer -> extension host) use the "ExtHost*" actors, e.g.
// ExtHostWorkspace.$initializeWorkspace and
// ExtHostExtensionService.$activateByEvent.
// -----------------------------------------------------------------------------
class VSCodeProtocol {
public:
    VSCodeProtocol(IPCClient* ipc);
    ~VSCodeProtocol();

    // Registers the inbound callbacks on the IPC client and prepares handlers.
    void initialize();

    // Dispatches one inbound RPC request and sends the corresponding reply.
    void handleRequest(const IPCClient::RpcRequest& req);

    // True when Vrutti has a handler for the call. A call without a handler is
    // answered with the benign default of its return type, so this tells a
    // caller whether the answer is the real value or the default.
    bool hasHandler(const std::string& shape, const std::string& method) const;

    // Handles a request issued by the webview (app-level, not extension host RPC).
    void handleLocalRequest(const std::string& method,
                            const std::shared_ptr<JsonNode>& params);

    // Sends a request to an Extension Host actor, addressed by numeric proxy id.
    int sendRequest(int proxyId,
                    const std::string& method,
                    const std::shared_ptr<JsonNode>& args,
                    std::function<void(const std::shared_ptr<JsonNode>&)> onResolve = nullptr,
                    std::function<void(const std::string&, const std::string&)> onReject = nullptr,
                    bool usesCancellation = false);

    // Sends a request to an Extension Host actor, addressed by shape name.
    //
    // A call that may be cancelled is marked as such: the host then hands
    // the extension a token that says when the call is not wanted any more.
    int sendRequest(const char* shapeName,
                    const std::string& method,
                    const std::shared_ptr<JsonNode>& args,
                    std::function<void(const std::shared_ptr<JsonNode>&)> onResolve = nullptr,
                    std::function<void(const std::string&, const std::string&)> onReject = nullptr,
                    bool usesCancellation = false);

    // Absolute path of the folder that was opened on startup (may be empty).
    void setWorkspaceFolder(const std::string& path) { m_workspaceFolder = path; }
    const std::string& workspaceFolder() const { return m_workspaceFolder; }

    // Forwards an event to the UI layer (webview).
    void emitToUi(const std::string& method, const std::shared_ptr<JsonNode>& params);

    // Fired when the start-up handshake is done.
    //
    // The handshake is the four calls that the host needs before it can run
    // an extension: the init data, the configuration, the workspace and the
    // first activation. When the callback runs, all four have been sent.
    void setOnHandshakeComplete(std::function<void()> cb) {
        m_onHandshakeComplete = std::move(cb);
    }

    // Result of a handled RPC call.
    struct HandlerResult {
        bool ok = true;
        std::shared_ptr<JsonNode> value;      // result payload (null == undefined)
        std::string errorMessage;
        std::string errorName = "Error";
    };

    using Handler = std::function<HandlerResult(const std::shared_ptr<JsonNode>& args)>;

    // A handler that answers later.
    //
    // Some calls cannot be answered on the spot: the answer may come from the
    // extension host itself, which is the peer that sent the request. The
    // handler gets the callbacks it must use to answer, and the router keeps
    // its hands off the request until one of them is called.
    //
    // The failure callback takes the message and the name of the error. The
    // name is the code the extension host expects, for example
    // "FileNotFound".
    using AsyncHandler = std::function<void(
        const std::shared_ptr<JsonNode>& args,
        std::function<void(const std::shared_ptr<JsonNode>&)> reply,
        std::function<void(const std::string&, const std::string&)> fail)>;

    // Registers a handler that answers later.
    void setAsyncHandler(const std::string& shape, const std::string& method,
                         AsyncHandler handler);

private:
    void registerHandlers();
    void onExtensionHostReady();
    void sendInitData();
    void sendConfigurationHandshake();
    void sendWorkspaceHandshake();
    void sendStartupActivation();

    // Publishes the list of available colour or icon themes to the UI.
    void emitThemeList(const std::string& method, bool icons);

    // The list of the available colour or icon themes.
    //
    // The list is asked before an extension goes away: once the folder of the
    // extension is gone, the editor can no longer tell which theme came from
    // it, and the theme of the user would stay in the settings with nothing
    // behind it.
    std::shared_ptr<JsonNode> themeList(bool icons);

    // Carries the new words of an output channel to the page.
    //
    // The host writes the output of an extension into a file and says how
    // far it wrote. The core reads only the part that the page has not seen
    // yet, so a channel that grows does not carry its whole file again on
    // every write.
    void emitOutputUpdate(const std::string& channelId, int mode,
                          long long till, bool hasTill);

    // Whether a theme of the list comes from the given extension.
    //
    // The name of the extension is the name of its package, the way the
    // themes of an extension are named.
    static bool themeBelongsTo(const std::shared_ptr<JsonNode>& themes,
                                const std::string& choice,
                                const std::string& packageName);

    // Forgets the themes of an extension that is gone.
    //
    // A theme of an extension that is not there any more cannot be shown:
    // the editor falls back to the built-in colours and to the built-in
    // icons, and the choice of the user is put back to "default", so that
    // the editor does not look for a theme that is not there on the next
    // start.
    void forgetThemesOf(const std::string& packageName,
                        const std::shared_ptr<JsonNode>& colors,
                        const std::shared_ptr<JsonNode>& icons);

    // --- the views of the extensions ------------------------------------------

    // The extension that gives a view.
    //
    // The name of the view is the name the extension gave to it. The answer
    // is empty when no extension gives such a view.
    std::string extensionThatGivesView(const std::string& viewType) const;

    // Wakes an extension up.
    //
    // The callback says whether the extension is awake now: an extension
    // that cannot be woken up is not a reason to stop the editor.
    void activateExtension(const std::string& event,
                           std::function<void(bool)> onDone);

    // --- the file system ------------------------------------------------------

    // The handle of the provider that serves the scheme of the URI, or -1
    // when the URI belongs to the native file system.
    int providerForUri(const std::shared_ptr<JsonNode>& uri) const;

    // Forwards a file system call to the provider of an extension.
    //
    // The handle of the provider is the first argument of the call on the
    // `ExtHostFileSystem` actor, the rest follows.
    void forwardToProvider(int handle,
                           const char* method,
                           const std::vector<std::shared_ptr<JsonNode>>& args,
                           const std::function<void(const std::shared_ptr<JsonNode>&)>& reply,
                           const std::function<void(const std::string&, const std::string&)>& fail);

    // --- the documents ---------------------------------------------------------

    // Publishes a document to the extension host.
    //
    // The host keeps a mirror of every document, and the text of the mirror
    // is what an extension reads. The mirror is fed by the delta of
    // `ExtHostDocumentsAndEditors.$acceptDocumentsAndEditorsDelta`.
    //
    // The call is answered when the host has taken the delta, because the
    // host resolves `workspace.openTextDocument()` only when the document is
    // in its mirror.
    void publishDocument(const std::string& key,
                         const std::shared_ptr<JsonNode>& uri,
                         std::function<void(bool, const std::string&)> done);

    // Tells the host about the documents that the store had to drop, so that
    // its mirror does not keep documents that no longer exist.
    void publishRemovedDocuments();

    // --- the extensions --------------------------------------------------------

    // Publishes the list of the extensions to the user interface.
    //
    // The list is the one of the service, so the interface and the extension
    // host always show the same extensions.
    void publishExtensionList();

    // Tells the extension host about the extensions that were added and
    // about the ones that were removed.
    //
    // The host keeps a registry of the extensions it knows. Without this
    // call an extension that was installed while the editor was open would
    // only be there after a restart.
    void sendExtensionDelta(const std::vector<vrutti::core::extensions::ExtensionDescription>& added,
                            const std::vector<vrutti::core::extensions::ExtensionDescription>& removed);

    // Wakes up the extensions that were added.
    //
    // The host does not wake an extension up by itself when it hears about
    // it: the caller says which event woke it up. The rule is the one of the
    // upstream workbench: an event that already happened, the star, or the
    // end of the start-up.
    void activateAddedExtensions(
        const std::vector<vrutti::core::extensions::ExtensionDescription>& added);

    // Installs an extension and tells the host about it.
    //
    // `location` is either the path of a `.vsix` file on the disk or the
    // address of one. The result is published to the user interface.
    void installExtension(const std::string& location, bool isAddress);

    // Removes an extension and tells the host about it.
    void removeExtension(const std::string& identifier);

    // Turns an extension on or off and tells the host about it.
    void toggleExtension(const std::string& identifier, bool enabled);

    // The file system of the core, used for the `file:` scheme.
    vrutti::core::fs::FileService m_fileService;

    // The documents of the core: the text that the extension host mirrors.
    vrutti::core::editor::DocumentStore m_documents;

    // The providers that extensions registered, by scheme and by handle.
    std::unordered_map<std::string, int> m_fsProviders;
    std::unordered_map<int, std::string> m_fsProviderSchemes;

    // The webviews of the extensions: the views of the sidebar and the tabs
    // of the panel that an extension fills with a page of its own.
    vrutti::core::webviews::WebviewService m_webviews;

    // The pickers of the extensions: the quick pick and the box in which
    // something is written.
    //
    // The service is the last one that is made, because it needs the core to
    // tell the page about the picker.
    QuickInputService m_quickInput;

    // The output channels of the extensions, by the id the core gave them.
    struct OutputChannel {
        std::string label;      // the name the extension gave the channel
        std::string path;       // the file the host writes the words into
        long long sent = 0;     // how far the page has already read
    };
    std::unordered_map<std::string, OutputChannel> m_outputChannels;
    int m_outputChannelCounter = 0;

    // The handles of the providers of the hover, as the host gave them.
    // Every one of them is asked when the page asks for the hover of a
    // place in a file.
    std::vector<long long> m_hoverProviders;

    // The handles of the providers of the completions, with the characters
    // that call one of them without being asked.
    std::vector<long long> m_completionProviders;
    std::unordered_map<long long, std::vector<std::string>> m_completionTriggerCharacters;

    // The messages of the extensions that wait for the answer of the user.
    // The page shows the words of a message with the buttons of it, and the
    // answer says which button was pressed: the number of it in the list of
    // the buttons, or nothing when the message was closed.
    std::mutex m_pendingMessagesMutex;
    std::unordered_map<long long, std::function<void(const std::shared_ptr<JsonNode>&)>> m_pendingMessages;
    long long m_messageCounter = 0;

    IPCClient* m_ipc;
    std::unordered_map<std::string, Handler> m_handlers;

    // The handlers that answer later.
    std::unordered_map<std::string, AsyncHandler> m_asyncHandlers;

    // The calls that were answered with the default because Vrutti has no
    // implementation for them. Each one is reported only once, so the log
    // shows the gap without repeating it on every call.
    std::set<std::string> m_reportedGaps;

    // Commands registered by extensions through MainThreadCommands.$registerCommand.
    std::vector<std::string> m_registeredCommands;

    // Status bar entries contributed by extensions.
    std::unordered_map<std::string, std::shared_ptr<JsonNode>> m_statusBarEntries;

    std::string m_workspaceFolder;
    bool m_initialized = false;
    bool m_handshakeDone = false;

    // The version of the list of the extensions. It grows every time the
    // host is told about a change, so the host knows that the list moved.
    int m_extensionVersionId = 1;

    // The events that the host was already told about. An extension that is
    // added later and that waits for one of these events has to be woken up
    // right away: the event already happened.
    std::set<std::string> m_requestedActivationEvents;

    // Fired when the start-up handshake is done.
    std::function<void()> m_onHandshakeComplete;
};

} // namespace vrutti::core::ipc
