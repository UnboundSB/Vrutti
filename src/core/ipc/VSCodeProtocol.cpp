#include "VSCodeProtocol.h"
#include "BridgeProtocol.h"
#include "../utils/ErrorCodes.h"
#include "../utils/Paths.h"
#include "VsCodeProxyIds.generated.h"
#include "VsCodeProxyFallbacks.generated.h"
#include "core/fs/FileService.h"
#include "core/fs/URI.h"
#include "core/utils/HttpDownload.h"
#include <iostream>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <cctype>
#include <fstream>
#include <mutex>
#include <sstream>
#include <set>
#include <thread>
#include "core/utils/Json.h"
#include "core/plugins/PluginLoader.h"
#include "core/plugins/SignalPluginLoader.h"
#include "core/config/ThemeSettings.h"

using namespace vrutti::core::utils;
// The alias is not `fs`: the enclosing namespace `vrutti::core` has a folder
// called `fs`, and that name would win over a global alias.
namespace stdfs = std::filesystem;

namespace {

    // --- argument helpers ------------------------------------------------------

    std::shared_ptr<JsonNode> argAt(const std::shared_ptr<JsonNode>& args, size_t index) {
        if (!args || args->type != JsonNode::Type::Array) return nullptr;
        if (index >= args->arrayElements.size()) return nullptr;
        return args->arrayElements[index];
    }

    // The name of an extension in lower case: the host compares the names of
    // the extensions in lower case as well.
    std::string toLowerIdentifier(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    std::string argString(const std::shared_ptr<JsonNode>& args, size_t index) {
        auto node = argAt(args, index);
        if (!node || node->type != JsonNode::Type::String) return "";
        return std::string(node->stringValue.data(), node->stringValue.length());
    }

    double argNumber(const std::shared_ptr<JsonNode>& args, size_t index) {
        auto node = argAt(args, index);
        if (!node || node->type != JsonNode::Type::Number) return 0.0;
        return node->numberValue;
    }

    bool argBool(const std::shared_ptr<JsonNode>& args, size_t index) {
        auto node = argAt(args, index);
        if (!node || node->type != JsonNode::Type::Boolean) return false;
        return node->boolValue;
    }

    // A flag of an options object, for example `overwrite` of the options of
    // a rename. The flag keeps the value it was given when it is missing.
    bool optionBool(const std::shared_ptr<JsonNode>& options, const char* name,
                    bool fallback = false) {
        if (!options || options->type != JsonNode::Type::Object) return fallback;
        auto node = options->get(name);
        if (!node || node->type != JsonNode::Type::Boolean) return fallback;
        return node->boolValue;
    }

    // The number of a field of an object. A field that is not there keeps
    // the value that was given.
    double numberField(const std::shared_ptr<JsonNode>& node, const char* name, double fallback) {
        if (!node || node->type != JsonNode::Type::Object) return fallback;
        auto field = node->get(name);
        if (!field || field->type != JsonNode::Type::Number) return fallback;
        return field->numberValue;
    }

    // The text of a field of an object. A field that is not there is empty.
    std::string textField(const std::shared_ptr<JsonNode>& node, const char* name) {
        if (!node || node->type != JsonNode::Type::Object) return "";
        auto field = node->get(name);
        if (!field || field->type != JsonNode::Type::String) return "";
        return std::string(field->stringValue.data(), field->stringValue.length());
    }

    // --- node builders ---------------------------------------------------------

    std::shared_ptr<JsonNode> makeString(std::string value) {
        return vrutti::core::utils::makeJsonString(std::move(value));
    }

    std::shared_ptr<JsonNode> makeNumber(double value) {
        auto node = std::make_shared<JsonNode>(JsonNode::Type::Number);
        node->numberValue = value;
        return node;
    }

    std::shared_ptr<JsonNode> makeBool(bool value) {
        auto node = std::make_shared<JsonNode>(JsonNode::Type::Boolean);
        node->boolValue = value;
        return node;
    }

    std::shared_ptr<JsonNode> makeNull() {
        return std::make_shared<JsonNode>(JsonNode::Type::Null);
    }

    std::shared_ptr<JsonNode> makeObject() {
        return std::make_shared<JsonNode>(JsonNode::Type::Object);
    }

    std::shared_ptr<JsonNode> makeArray() {
        return std::make_shared<JsonNode>(JsonNode::Type::Array);
    }

    // --- the benign answer for a call without an implementation ---------------

    // The fallback table is sorted by key, so it can be searched.
    const vrutti::core::ipc::FallbackEntry* findFallback(const std::string& key) {
        int low = 0;
        int high = vrutti::core::ipc::FALLBACK_COUNT - 1;
        while (low <= high) {
            int middle = (low + high) / 2;
            int order = key.compare(vrutti::core::ipc::FALLBACKS[middle].key);
            if (order == 0) return &vrutti::core::ipc::FALLBACKS[middle];
            if (order < 0) high = middle - 1;
            else low = middle + 1;
        }
        return nullptr;
    }

    std::shared_ptr<JsonNode> fallbackValue(vrutti::core::ipc::FallbackKind kind) {
        switch (kind) {
            case vrutti::core::ipc::FallbackKind::EmptyString: return makeString("");
            case vrutti::core::ipc::FallbackKind::Zero:       return makeNumber(0);
            case vrutti::core::ipc::FallbackKind::False:      return makeBool(false);
            case vrutti::core::ipc::FallbackKind::EmptyArray: return makeArray();
            case vrutti::core::ipc::FallbackKind::Null:
            default:                                          return makeNull();
        }
    }

    void setProp(const std::shared_ptr<JsonNode>& obj, const std::string& key,
                 const std::shared_ptr<JsonNode>& value) {
        if (!obj || obj->type != JsonNode::Type::Object) return;
        // Object keys are owned by the tree, so they stay valid for as long as
        // the node itself does.
        obj->objectProperties.emplace_back(key, value);
    }

    // Builds an empty `IConfigurationModel`: { contents, keys, overrides }.
    // An empty object is *not* a valid model -- the host throws while parsing
    // it, which breaks every extension that reads a setting.
    std::shared_ptr<JsonNode> makeConfigurationModel() {
        auto model = makeObject();
        setProp(model, "contents", makeObject());
        setProp(model, "keys", makeArray());
        setProp(model, "overrides", makeArray());
        return model;
    }

    // --- URI helpers -----------------------------------------------------------

    // Builds a `file:` UriComponents object from a native filesystem path.
    // VS Code represents Windows paths as "/c:/dir/file" in the `path` field.
    std::shared_ptr<JsonNode> makeFileUri(const std::string& nativePath) {
        std::string p = nativePath;
        std::replace(p.begin(), p.end(), '\\', '/');

        // Lowercase a leading Windows drive letter, matching URI.file().
        if (p.size() >= 2 && std::isalpha(static_cast<unsigned char>(p[0])) && p[1] == ':') {
            p[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(p[0])));
        }
        if (p.empty() || p[0] != '/') p = "/" + p;

        auto uri = makeObject();
        setProp(uri, "scheme", makeString("file"));
        setProp(uri, "path", makeString(p));
        return uri;
    }

    // Extracts a native filesystem path from a `file:` UriComponents object.
    std::string uriToPath(const std::shared_ptr<JsonNode>& uri) {
        if (!uri || uri->type != JsonNode::Type::Object) return "";
        auto schemeNode = uri->get("scheme");
        if (schemeNode && schemeNode->type == JsonNode::Type::String &&
            schemeNode->stringValue != "file") {
            return "";
        }
        auto pathNode = uri->get("path");
        if (!pathNode || pathNode->type != JsonNode::Type::String) return "";
        std::string p(pathNode->stringValue.data(), pathNode->stringValue.length());

        // "/c:/dir/file" -> "c:/dir/file"
        if (p.size() >= 3 && p[0] == '/' && std::isalpha(static_cast<unsigned char>(p[1])) && p[2] == ':') {
            p = p.substr(1);
        }
#ifdef _WIN32
        std::replace(p.begin(), p.end(), '/', '\\');
#endif
        return p;
    }

    std::string sanitizeExtensionId(const std::string& id) {
        std::string out;
        out.reserve(id.size());
        for (char c : id) {
            if (std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '_') {
                out += c;
            }
        }
        return out;
    }

    // The scheme of a URI object, for example "file".
    std::string uriScheme(const std::shared_ptr<JsonNode>& uri) {
        if (!uri || uri->type != JsonNode::Type::Object) return "";
        auto node = uri->get("scheme");
        if (!node || node->type != JsonNode::Type::String) return "";
        return std::string(node->stringValue.data(), node->stringValue.length());
    }

    // The path of a URI object, without touching it: "/c:/dir/file.txt".
    std::string uriPathOf(const std::shared_ptr<JsonNode>& uri) {
        if (!uri || uri->type != JsonNode::Type::Object) return "";
        auto node = uri->get("path");
        if (!node || node->type != JsonNode::Type::String) return "";
        return std::string(node->stringValue.data(), node->stringValue.length());
    }

    // A string field of an options object, for example the `language` of the
    // options of a document. The value is the fallback when the field is
    // missing.
    std::string optionString(const std::shared_ptr<JsonNode>& options,
                             const char* name,
                             const std::string& fallback) {
        if (!options || options->type != JsonNode::Type::Object) return fallback;
        auto node = options->get(name);
        if (!node || node->type != JsonNode::Type::String) return fallback;
        return std::string(node->stringValue.data(), node->stringValue.length());
    }

    // The options of a file system call: an object with the flag `overwrite`
    // or `recursive` and the other flags that travel with it.
    std::shared_ptr<JsonNode> boolOption(const std::shared_ptr<JsonNode>& options,
                                         const char* name, bool fallback) {
        auto result = makeObject();
        bool value = fallback;
        if (options && options->type == JsonNode::Type::Object) {
            auto node = options->get(name);
            if (node && node->type == JsonNode::Type::Boolean) value = node->boolValue;
        }
        setProp(result, name, makeBool(value));
        return result;
    }

} // namespace

namespace vrutti::core::ipc {

VSCodeProtocol::VSCodeProtocol(IPCClient* ipc)
    : m_ipc(ipc),
      m_webviews(
          [this](const std::string& shape, const std::string& method,
                 const std::shared_ptr<JsonNode>& args,
                 vrutti::core::webviews::WebviewService::HostCall call) {
              this->sendRequest(shape.c_str(), method, args, call.onResolve, call.onReject,
                                call.usesCancellation);
          },
          [this](const std::string& method, const std::shared_ptr<JsonNode>& params) {
              this->emitToUi(method, params);
          },
          [this](const std::string& viewType) {
              return this->extensionThatGivesView(viewType);
          },
          [this](const std::string& event,
                 std::function<void(bool)> onDone) {
              this->activateExtension(event, onDone);
          }),
      m_quickInput(
          [this](const std::string& method, const std::shared_ptr<JsonNode>& params) {
              this->emitToUi(method, params);
          }) {}

VSCodeProtocol::~VSCodeProtocol() {
    // Unload extension host plugin if it was loaded (signal-based loading)
    auto& signalLoader = vrutti::core::plugins::SignalPluginLoader::instance();
    if (signalLoader.isLoaded("VSCodeExtHostService")) {
        signalLoader.unload("VSCodeExtHostService");
        std::cout << "[VSCodeProtocol] Unloaded extension host plugin" << std::endl;
    }
    
    // Unload theme plugin if it was loaded
    if (signalLoader.isLoaded("ThemeService")) {
        signalLoader.unload("ThemeService");
        std::cout << "[VSCodeProtocol] Unloaded theme plugin" << std::endl;
    }
}

void VSCodeProtocol::initialize() {
    if (m_initialized) return;
    m_initialized = true;

    // The Extension Host announces itself with {"type":"ready"} once its socket
    // is up. Only then is it safe to push the init payload: the host waits for
    // it before constructing any of its services.
    m_ipc->setOnReady([this]() {
        this->onExtensionHostReady();
    });

    m_ipc->setOnRequest([this](const IPCClient::RpcRequest& req) {
        this->handleRequest(req);
    });

    // Requests coming from the webview. These are app-level commands, not
    // extension host RPC -- they are either handled locally or translated into
    // a proper extension host RPC call.
    m_ipc->setOnLocalRequest([this](const std::string& method,
                                    const std::shared_ptr<JsonNode>& params) {
        this->handleLocalRequest(method, params);
    });

    registerHandlers();
    std::cout << "[VSCodeProtocol] Initialized (" << m_handlers.size()
              << " extension host RPC handlers registered)\n";
}

void VSCodeProtocol::emitToUi(const std::string& method, const std::shared_ptr<JsonNode>& params) {
    m_ipc->emitEvent(method, params);
}

void VSCodeProtocol::emitThemeList(const std::string& method, bool icons) {
    auto parsed = themeList(icons);
    if (!parsed) return;
    emitToUi(method, parsed);
}

std::shared_ptr<JsonNode> VSCodeProtocol::themeList(bool icons) {
    // Emit signal to load theme plugin on-demand
    auto& signalLoader = vrutti::core::plugins::SignalPluginLoader::instance();
    signalLoader.registerSignal("themes", "ThemeService");
    auto* plugin = signalLoader.emit("themes");
    if (!plugin) return nullptr;

    std::string list = plugin->executeCommand(icons ? "listIcons" : "list", "");
    auto parsed = JsonParser::parse(list);
    if (!parsed || parsed->type != JsonNode::Type::Array) return nullptr;
    return parsed;
}

void VSCodeProtocol::emitOutputUpdate(const std::string& channelId, int mode,
                                      long long till, bool hasTill) {
    auto it = m_outputChannels.find(channelId);
    if (it == m_outputChannels.end()) return;
    OutputChannel& channel = it->second;

    // The modes of the host: 1 appends at the end, 2 replaces everything,
    // 3 clears the channel.
    const int kAppend = 1;
    const int kReplace = 2;
    const int kClear = 3;

    auto sayClear = [&]() {
        auto ev = makeObject();
        setProp(ev, "channel", makeString(channel.label));
        emitToUi("output/clear", ev);
    };

    if (mode == kClear) {
        sayClear();
        channel.sent = hasTill ? till : 0;
        return;
    }

    if (channel.path.empty()) return;

    std::error_code ec;
    if (!stdfs::exists(channel.path, ec)) return;

    std::ifstream file(channel.path, std::ios::binary);
    if (!file) return;
    file.seekg(0, std::ios::end);
    const long long size = static_cast<long long>(file.tellg());
    if (size < 0) return;

    if (mode == kReplace) {
        sayClear();
        channel.sent = 0;
    }

    long long start = channel.sent;
    long long end = hasTill ? till : size;
    if (end > size) end = size;
    if (start > size) start = size;
    if (start < 0) start = 0;
    if (end <= start) return;

    file.seekg(start);
    std::string bytes(static_cast<size_t>(end - start), '\0');
    file.read(&bytes[0], bytes.size());
    const long long readBytes = static_cast<long long>(file.gcount());
    if (readBytes <= 0) return;
    bytes.resize(static_cast<size_t>(readBytes));

    channel.sent = start + readBytes;

    auto ev = makeObject();
    setProp(ev, "channel", makeString(channel.label));
    setProp(ev, "text", makeString(bytes));
    emitToUi("output/log", ev);
}

bool VSCodeProtocol::themeBelongsTo(const std::shared_ptr<JsonNode>& themes,
                                     const std::string& choice,
                                     const std::string& packageName) {
    if (!themes || themes->type != JsonNode::Type::Array) return false;
    if (choice.empty() || packageName.empty()) return false;

    for (const auto& entry : themes->arrayElements) {
        if (!entry || entry->type != JsonNode::Type::Object) continue;

        // The theme has to come from the extension that is going away.
        auto owner = entry->get("extensionName");
        if (!owner || owner->type != JsonNode::Type::String) continue;
        if (std::string(owner->stringValue) != packageName) continue;

        // The choice of the user may be the name of the theme or the label
        // that is shown for it.
        auto id = entry->get("id");
        if (id && id->type == JsonNode::Type::String &&
            std::string(id->stringValue) == choice) {
            return true;
        }
        auto label = entry->get("label");
        if (label && label->type == JsonNode::Type::String &&
            std::string(label->stringValue) == choice) {
            return true;
        }
    }
    return false;
}

void VSCodeProtocol::forgetThemesOf(const std::string& packageName,
                                    const std::shared_ptr<JsonNode>& colors,
                                    const std::shared_ptr<JsonNode>& icons) {
    if (packageName.empty()) return;

    // The colours.
    const std::string colorChoice = vrutti::core::config::rememberedThemeChoice(false);
    if (!colorChoice.empty() && colorChoice != "default" &&
        themeBelongsTo(colors, colorChoice, packageName)) {
        vrutti::core::config::rememberThemeChoice(false, "default");
        emitToUi("theme/load", makeNull());
        std::cout << "[VSCodeProtocol] the theme '" << colorChoice
                  << "' is gone with its extension: the built-in colours are used\n";
    }

    // The icons.
    const std::string iconChoice = vrutti::core::config::rememberedThemeChoice(true);
    if (!iconChoice.empty() && iconChoice != "default" &&
        themeBelongsTo(icons, iconChoice, packageName)) {
        vrutti::core::config::rememberThemeChoice(true, "default");
        emitToUi("icon_theme/load", makeNull());
        std::cout << "[VSCodeProtocol] the icons '" << iconChoice
                  << "' are gone with their extension: the built-in icons are used\n";
    }
}

int VSCodeProtocol::sendRequest(int proxyId,
                                const std::string& method,
                                const std::shared_ptr<JsonNode>& args,
                                std::function<void(const std::shared_ptr<JsonNode>&)> onResolve,
                                std::function<void(const std::string&, const std::string&)> onReject,
                                bool usesCancellation) {
    return m_ipc->sendRequest(proxyId, method, args, std::move(onResolve), std::move(onReject),
                              0, usesCancellation);
}

int VSCodeProtocol::sendRequest(const char* shapeName,
                                const std::string& method,
                                const std::shared_ptr<JsonNode>& args,
                                std::function<void(const std::shared_ptr<JsonNode>&)> onResolve,
                                std::function<void(const std::string&, const std::string&)> onReject,
                                bool usesCancellation) {
    int id = proxy::shapeId(shapeName);
    if (id < 0) {
        vrutti::core::utils::reportError("VSCodeProtocol",
            vrutti::core::utils::ErrorCode::IpcUnknownShape,
            std::string("unknown extension host shape: ") + shapeName);
        if (onReject) {
            onReject(std::string("Unknown extension host shape: ") + shapeName,
                     "UnknownShape");
        }
        return -1;
    }
    return sendRequest(id, method, args, std::move(onResolve), std::move(onReject),
                       usesCancellation);
}

// -----------------------------------------------------------------------------
// Start-up handshake
//
// The order below mirrors the upstream workbench:
//
//   1. init data                -> the host builds its services
//   2. $initializeConfiguration -> opens the barrier in front of the
//                                  configuration provider; without it every
//                                  extension that reads a setting hangs
//   3. $initializeWorkspace     -> opens the barrier that lets the host start
//                                  the extension host and activate extensions
//   4. $activateByEvent         -> triggers "onStartupFinished" extensions
//
// Skipping step 2 leaves the host waiting forever on
// `_extHostConfiguration.getConfigProvider()`; skipping step 3 leaves it
// waiting forever on `_extHostWorkspace.waitForInitializeCall()`.
// -----------------------------------------------------------------------------

void VSCodeProtocol::onExtensionHostReady() {
    if (m_handshakeDone) return;
    m_handshakeDone = true;

    std::cout << "[VSCodeProtocol] Extension Host ready -- starting handshake\n";
    sendInitData();
    sendConfigurationHandshake();
    sendWorkspaceHandshake();
    sendStartupActivation();

    if (m_onHandshakeComplete) m_onHandshakeComplete();
}

void VSCodeProtocol::sendInitData() {
    // Register extension host signal for on-demand loading (no DLL loaded yet)
    // Plugin will load only when extension host is actually needed
    auto& signalLoader = vrutti::core::plugins::SignalPluginLoader::instance();
    signalLoader.registerSignal("extensions", "VSCodeExtHostService");
    std::cout << "[VSCodeProtocol] Registered extensions signal (plugin will load on-demand)" << std::endl;
    
    // For now, we still need to load it to get init data
    // TODO: Defer this until extension host is actually needed
    auto* plugin = signalLoader.emit("extensions");
    if (!plugin) {
        vrutti::core::utils::reportError("VSCodeProtocol",
            vrutti::core::utils::ErrorCode::PluginLoadFailed,
            "VSCodeExtHostService.dll -- the extension host will not initialise");
        return;
    }

    std::string payload = plugin->executeCommand("getInitData", m_workspaceFolder);
    if (payload.empty() || payload == "{}") {
        vrutti::core::utils::reportError("VSCodeProtocol",
            vrutti::core::utils::ErrorCode::IpcHandshakeFailed,
            "the extension host init data was empty");
        return;
    }

    // The bridge JSON-stringifies `data`, so it must be an object -- not a
    // string containing JSON (that was the original bug).
    auto initData = JsonParser::parse(payload);
    if (!initData || initData->type != JsonNode::Type::Object) {
        vrutti::core::utils::reportError("VSCodeProtocol",
            vrutti::core::utils::ErrorCode::JsonRootNotObject,
            "the extension host init data is not a JSON object");
        return;
    }

    m_ipc->sendInitData(initData);
    std::cout << "[VSCodeProtocol] Sent extension host init data ("
              << payload.size() << " bytes)\n";
}

void VSCodeProtocol::sendConfigurationHandshake() {
    // IConfigurationInitData = IConfigurationData + configurationScopes.
    // Every model is an IConfigurationModel: { contents, keys, overrides }.
    auto data = makeObject();
    setProp(data, "defaults", makeConfigurationModel());
    setProp(data, "policy", makeConfigurationModel());
    setProp(data, "application", makeConfigurationModel());
    setProp(data, "userLocal", makeConfigurationModel());
    setProp(data, "userRemote", makeConfigurationModel());
    setProp(data, "workspace", makeConfigurationModel());
    setProp(data, "folders", makeArray());
    setProp(data, "configurationScopes", makeArray());

    auto args = makeArray();
    args->arrayElements.push_back(data);

    sendRequest(proxy::Ext::ExtHostConfiguration, "$initializeConfiguration", args,
        [](const std::shared_ptr<JsonNode>&) {
            std::cout << "[VSCodeProtocol] Configuration initialised on the extension host\n";
        },
        [](const std::string& err, const std::string&) {
            std::cerr << "[VSCodeProtocol] $initializeConfiguration failed: " << err << "\n";
        });
}

void VSCodeProtocol::sendWorkspaceHandshake() {
    // IWorkspaceData: { id, name, folders: [{ uri, name, index }] }
    auto workspace = makeObject();

    std::string folder = m_workspaceFolder;
    std::string id = "vrutti-workspace";
    std::string name = "Vrutti Workspace";

    if (!folder.empty()) {
        stdfs::path p(folder);
        name = p.filename().string();
        if (name.empty()) name = folder;
        id = sanitizeExtensionId(name);
        if (id.empty()) id = "vrutti-workspace";
    }

    setProp(workspace, "id", makeString(id));
    setProp(workspace, "name", makeString(name));

    auto folders = makeArray();
    if (!folder.empty()) {
        auto entry = makeObject();
        setProp(entry, "uri", makeFileUri(folder));
        setProp(entry, "name", makeString(name));
        setProp(entry, "index", makeNumber(0));
        folders->arrayElements.push_back(entry);
    }
    setProp(workspace, "folders", folders);

    auto args = makeArray();
    args->arrayElements.push_back(workspace);
    args->arrayElements.push_back(makeBool(true)); // trusted

    sendRequest(proxy::Ext::ExtHostWorkspace, "$initializeWorkspace", args,
        [](const std::shared_ptr<JsonNode>&) {
            std::cout << "[VSCodeProtocol] Workspace initialised on the extension host\n";
        },
        [](const std::string& err, const std::string&) {
            std::cerr << "[VSCodeProtocol] $initializeWorkspace failed: " << err << "\n";
        });
}

void VSCodeProtocol::sendStartupActivation() {
    // ActivationKind.Normal == 0, ActivationKind.Immediate == 1
    auto args = makeArray();
    args->arrayElements.push_back(makeString("onStartupFinished"));
    args->arrayElements.push_back(makeNumber(0));

    // The event happened. An extension that is installed later and that
    // waits for it has to be woken up right away.
    m_requestedActivationEvents.insert("onStartupFinished");

    sendRequest(proxy::Ext::ExtHostExtensionService, "$activateByEvent", args,
        [](const std::shared_ptr<JsonNode>&) {
            std::cout << "[VSCodeProtocol] Startup activation requested\n";
        },
        [](const std::string& err, const std::string&) {
            std::cerr << "[VSCodeProtocol] $activateByEvent failed: " << err << "\n";
        });
}

// -----------------------------------------------------------------------------
// Inbound dispatch
// -----------------------------------------------------------------------------

bool VSCodeProtocol::hasHandler(const std::string& shape, const std::string& method) const {
    const std::string key = shape + "." + method;
    return m_handlers.find(key) != m_handlers.end() ||
           m_asyncHandlers.find(key) != m_asyncHandlers.end();
}

void VSCodeProtocol::setAsyncHandler(const std::string& shape, const std::string& method,
                                     AsyncHandler handler) {
    m_asyncHandlers[shape + "." + method] = std::move(handler);
}

void VSCodeProtocol::handleRequest(const IPCClient::RpcRequest& req) {
    const char* shape = proxy::shapeName(req.proxyId);
    std::string key;
    if (shape) {
        key = std::string(shape) + "." + req.method;
    } else {
        key = req.method;
    }

    // Acknowledge first so the host knows the request was received.
    m_ipc->sendAck(req.reqId);

    // A handler that answers later gets the callbacks it must use. The
    // router keeps its hands off the request until one of them is called.
    auto asyncIt = m_asyncHandlers.find(key);
    if (asyncIt != m_asyncHandlers.end()) {
        const int reqId = req.reqId;
        // The answer may come much later -- the user may take a minute to
        // choose something in a picker of an extension -- and it may come
        // from another thread: the picker that nobody answered is given up
        // on by the thread of the service. The client is therefore taken by
        // its address and not through this object, which may be gone by
        // then.
        IPCClient* ipc = m_ipc;
        try {
            asyncIt->second(
                req.args,
                [ipc, reqId](const std::shared_ptr<JsonNode>& value) {
                    if (!value) {
                        // Nothing at all. The host reads the missing result
                        // as `undefined`, which is not the same thing as
                        // `null`: an extension that asked the user a
                        // question expects `undefined` when the user chose
                        // nothing.
                        ipc->sendReplyUndefined(reqId);
                        return;
                    }
                    ipc->sendReply(reqId, value);
                },
                [ipc, reqId](const std::string& message, const std::string& name) {
                    ipc->sendReplyError(reqId, message, name);
                });
        } catch (const std::exception& e) {
            m_ipc->sendReplyError(reqId, e.what(), "Error");
        } catch (...) {
            m_ipc->sendReplyError(reqId,
                "Unknown error in extension host RPC handler", "Error");
        }
        return;
    }

    auto it = m_handlers.find(key);
    if (it == m_handlers.end()) {
        // The feature is not implemented. The extension host turns an error
        // reply into a rejected promise, and most of these calls are not
        // awaited, so the rejection becomes an unhandled rejection and the
        // extension looks broken instead of limited.
        //
        // So the call is answered with the benign default of its return type.
        // The gap is still reported, but only once per call, so the log
        // shows what is missing without drowning in it.
        const bool firstTime = m_reportedGaps.insert(key).second;
        if (firstTime) {
            vrutti::core::utils::reportError("VSCodeProtocol",
                vrutti::core::utils::ErrorCode::IpcHandlerMissing,
                "no handler for " + key + " -- answered with the default");
        }

        const auto* fallback = findFallback(key);
        m_ipc->sendReply(req.reqId,
            fallback ? fallbackValue(fallback->kind) : makeNull());
        return;
    }

    HandlerResult result;
    try {
        result = it->second(req.args);
    } catch (const std::exception& e) {
        result = HandlerResult();
        result.ok = false;
        result.errorMessage = e.what();
    } catch (...) {
        result = HandlerResult();
        result.ok = false;
        result.errorMessage = "Unknown error in extension host RPC handler";
    }

    if (result.ok) {
        m_ipc->sendReply(req.reqId, result.value ? result.value : makeNull());
    } else {
        m_ipc->sendReplyError(req.reqId, result.errorMessage, result.errorName);
    }
}

namespace {
    VSCodeProtocol::HandlerResult okResult(std::shared_ptr<JsonNode> value = nullptr) {
        VSCodeProtocol::HandlerResult r;
        r.ok = true;
        r.value = value ? value : makeNull();
        return r;
    }

    VSCodeProtocol::HandlerResult failResult(const std::string& message) {
        VSCodeProtocol::HandlerResult r;
        r.ok = false;
        r.errorMessage = message;
        return r;
    }
} // namespace

// -----------------------------------------------------------------------------
// Local (webview) requests
// -----------------------------------------------------------------------------

void VSCodeProtocol::handleLocalRequest(const std::string& method,
                                        const std::shared_ptr<JsonNode>& params) {
    // The page may only call the methods that the core knows, and only
    // with the parameters that the core expects. The page is not a trusted
    // caller: it may be the page of the editor, or the page of a panel that
    // an extension filled with text of its own.
    //
    // A message that breaks the rules is dropped and written into the log.
    // It is not answered with an error: the rule of the editor is that a
    // missing feature is answered with the benign default of its return
    // type, and the page does not wait for an answer at all.
    if (!isAllowedBridgeMethod(method)) {
        std::cerr << "[VSCodeProtocol] The page asked for a method that does not exist: '"
                  << method.substr(0, kMaxBridgeMethodLength) << "'\n";
        return;
    }
    if (!checkBridgeParams(method, params)) {
        std::cerr << "[VSCodeProtocol] The page sent a message with the wrong shape for '"
                  << method << "'\n";
        return;
    }

    if (method == "extensions/activateEvent") {
        std::string event = "onStartupFinished";
        if (params && params->type == JsonNode::Type::Object) {
            auto evNode = params->get("event");
            if (evNode && evNode->type == JsonNode::Type::String) {
                event = std::string(evNode->stringValue.data(), evNode->stringValue.length());
            }
        }
        auto args = makeArray();
        args->arrayElements.push_back(makeString(event));
        args->arrayElements.push_back(makeNumber(0)); // ActivationKind.Normal
        sendRequest(proxy::Ext::ExtHostExtensionService, "$activateByEvent", args,
            [](const std::shared_ptr<JsonNode>&) {},
            [event](const std::string& err, const std::string&) {
                std::cerr << "[VSCodeProtocol] $activateByEvent('" << event << "') failed: " << err << "\n";
            });
        return;
    }

    if (method == "extensions/request_installed") {
        publishExtensionList();

        // The settings UI lists the available themes next to the installed
        // extensions, so they are published together.
        emitThemeList("themes/available", false);
        emitThemeList("icon_themes/available", true);
        return;
    }

    if (method == "window/answerMessage") {
        // The page says which button of a message was pressed. The number
        // is the one of the list of the buttons of the message; a message
        // without a number was closed and nothing was chosen.
        const double reqId = numberField(params, "reqId", 0);
        auto answer = params ? params->get("index") : nullptr;
        std::function<void(const std::shared_ptr<JsonNode>&)> reply;
        {
            std::lock_guard<std::mutex> lock(m_pendingMessagesMutex);
            auto it = m_pendingMessages.find(static_cast<long long>(reqId));
            if (it != m_pendingMessages.end()) {
                reply = it->second;
                m_pendingMessages.erase(it);
            }
        }
        if (reply) {
            reply(answer && answer->type == JsonNode::Type::Number
                      ? makeNumber(answer->numberValue)
                      : makeNull());
        }
        return;
    }

    if (method == "languages/hover") {
        // The page asks for the words of the hover at a place in a file.
        // Every provider of the hover that the host registered is asked,
        // and the first answer that has words in it reaches the page. The
        // host counts the lines of a place from one, so the place of the
        // page is moved by one on the way through.
        const double requestId = numberField(params, "requestId", 0);
        std::string fileId = textField(params, "fileId");
        if (fileId.rfind("file:///", 0) == 0) fileId = fileId.substr(8);
        else if (fileId.rfind("file://", 0) == 0) fileId = fileId.substr(7);

        if (fileId.empty() || m_hoverProviders.empty()) {
            auto ev = makeObject();
            setProp(ev, "requestId", makeNumber(requestId));
            setProp(ev, "hover", makeNull());
            emitToUi("editor/hover", ev);
            return;
        }

        auto resource = makeFileUri(fileId);
        auto position = makeObject();
        setProp(position, "lineNumber", makeNumber(numberField(params, "line", 0) + 1));
        setProp(position, "column", makeNumber(numberField(params, "character", 0) + 1));

        for (long long handle : m_hoverProviders) {
            auto args = makeArray();
            args->arrayElements.push_back(makeNumber(static_cast<double>(handle)));
            args->arrayElements.push_back(resource);
            args->arrayElements.push_back(position);
            sendRequest(proxy::Ext::ExtHostLanguageFeatures, "$provideHover", args,
                [this, requestId](const std::shared_ptr<JsonNode>& res) {
                    auto ev = makeObject();
                    setProp(ev, "requestId", makeNumber(requestId));
                    setProp(ev, "hover", res ? res : makeNull());
                    emitToUi("editor/hover", ev);
                },
                [this, requestId](const std::string& err, const std::string&) {
                    std::cerr << "[VSCodeProtocol] $provideHover failed: " << err << "\n";
                    auto ev = makeObject();
                    setProp(ev, "requestId", makeNumber(requestId));
                    setProp(ev, "hover", makeNull());
                    emitToUi("editor/hover", ev);
                },
                true); // the call may be called off: the host hands the token
        }
        return;
    }

    if (method == "languages/completion") {
        // The page asks for the completions at a place in a file. The
        // answer of the host is the compacted form of the list, and the
        // page knows how to read it. When more than one provider is
        // registered, the first answer that has completions in it wins.
        const double requestId = numberField(params, "requestId", 0);
        std::string fileId = textField(params, "fileId");
        if (fileId.rfind("file:///", 0) == 0) fileId = fileId.substr(8);
        else if (fileId.rfind("file://", 0) == 0) fileId = fileId.substr(7);

        if (fileId.empty() || m_completionProviders.empty()) {
            auto ev = makeObject();
            setProp(ev, "requestId", makeNumber(requestId));
            setProp(ev, "list", makeNull());
            emitToUi("editor/completion", ev);
            return;
        }

        auto resource = makeFileUri(fileId);
        auto position = makeObject();
        setProp(position, "lineNumber", makeNumber(numberField(params, "line", 0) + 1));
        setProp(position, "column", makeNumber(numberField(params, "character", 0) + 1));

        // The kind of the call: the page asks without a character that
        // called it, so the kind is the one of a plain invocation.
        auto completionContext = makeObject();
        setProp(completionContext, "triggerKind", makeNumber(0));

        for (long long handle : m_completionProviders) {
            auto args = makeArray();
            args->arrayElements.push_back(makeNumber(static_cast<double>(handle)));
            args->arrayElements.push_back(resource);
            args->arrayElements.push_back(position);
            args->arrayElements.push_back(completionContext);
            sendRequest(proxy::Ext::ExtHostLanguageFeatures, "$provideCompletionItems", args,
                [this, requestId](const std::shared_ptr<JsonNode>& res) {
                    auto ev = makeObject();
                    setProp(ev, "requestId", makeNumber(requestId));
                    setProp(ev, "list", res ? res : makeNull());
                    emitToUi("editor/completion", ev);
                },
                [this, requestId](const std::string& err, const std::string&) {
                    std::cerr << "[VSCodeProtocol] $provideCompletionItems failed: " << err << "\n";
                    auto ev = makeObject();
                    setProp(ev, "requestId", makeNumber(requestId));
                    setProp(ev, "list", makeNull());
                    emitToUi("editor/completion", ev);
                },
                true);
        }
        return;
    }

    if (method == "extensions/install") {
        // The extension is either a file on the disk or an address. The
        // address is fetched first, and the file is installed from there.
        std::string location;
        bool isAddress = false;
        if (params && params->type == JsonNode::Type::Object) {
            auto pathNode = params->get("path");
            if (pathNode && pathNode->type == JsonNode::Type::String) {
                location = std::string(pathNode->stringValue.data(), pathNode->stringValue.length());
            }
            auto urlNode = params->get("url");
            if (urlNode && urlNode->type == JsonNode::Type::String && location.empty()) {
                location = std::string(urlNode->stringValue.data(), urlNode->stringValue.length());
                isAddress = true;
            }
        }
        if (location.empty()) {
            auto error = makeObject();
            setProp(error, "message", makeString("the extension has no file"));
            emitToUi("extensions/error", error);
            return;
        }
        installExtension(location, isAddress);
        return;
    }

    if (method == "extensions/uninstall") {
        std::string identifier;
        if (params && params->type == JsonNode::Type::Object) {
            auto idNode = params->get("id");
            if (!idNode || idNode->type != JsonNode::Type::String) {
                idNode = params->get("identifier");
            }
            if (idNode && idNode->type == JsonNode::Type::String) {
                identifier = std::string(idNode->stringValue.data(), idNode->stringValue.length());
            }
        }
        if (identifier.empty()) {
            auto error = makeObject();
            setProp(error, "message", makeString("the extension has no name"));
            emitToUi("extensions/error", error);
            return;
        }
        removeExtension(identifier);
        return;
    }

    if (method == "extensions/enable" || method == "extensions/disable") {
        std::string identifier;
        if (params && params->type == JsonNode::Type::Object) {
            auto idNode = params->get("id");
            if (!idNode || idNode->type != JsonNode::Type::String) {
                idNode = params->get("identifier");
            }
            if (idNode && idNode->type == JsonNode::Type::String) {
                identifier = std::string(idNode->stringValue.data(), idNode->stringValue.length());
            }
        }
        if (identifier.empty()) {
            auto error = makeObject();
            setProp(error, "message", makeString("the extension has no name"));
            emitToUi("extensions/error", error);
            return;
        }
        toggleExtension(identifier, method == "extensions/enable");
        return;
    }

    if (method == "themes/available" || method == "icon_themes/available") {
        emitThemeList(method, method == "icon_themes/available");
        return;
    }

    if (method == "theme/set" || method == "icon_theme/set") {
        bool icons = (method == "icon_theme/set");
        std::string wanted;
        if (params && params->type == JsonNode::Type::Object) {
            if (auto nameNode = params->get("name");
                nameNode && nameNode->type == JsonNode::Type::String) {
                wanted = std::string(nameNode->stringValue);
            }
            if (wanted.empty()) {
                if (auto idNode = params->get("id");
                    idNode && idNode->type == JsonNode::Type::String) {
                    wanted = std::string(idNode->stringValue);
                }
            }
        }

        // The choice of the user is kept.
        //
        // The theme of the last time is the theme of this time: the core
        // writes the name of the theme in the settings, and the page asks
        // for it when the editor starts. The cache of the page is only a
        // quick way to have the theme before the core answers -- the truth
        // is in the settings, and it is there even when the cache is
        // cleared.
        auto keepTheChoice = [icons](const std::string& name) {
            vrutti::core::config::rememberThemeChoice(icons, name);
        };

        // "default" means: fall back to the built-in colours.
        if (wanted.empty() || wanted == "default") {
            keepTheChoice("default");
            emitToUi(icons ? "icon_theme/load" : "theme/load", makeNull());
            return;
        }

        // Emit signal to load theme plugin on-demand
        auto& signalLoader = vrutti::core::plugins::SignalPluginLoader::instance();
        signalLoader.registerSignal("themes", "ThemeService");
        auto* plugin = signalLoader.emit("themes");
        if (!plugin) {
            std::cerr << "[VSCodeProtocol] Could not load the theme service -- the theme cannot be applied\n";
            return;
        }

        std::string payload = plugin->executeCommand(icons ? "loadIcon" : "load", wanted);
        auto theme = JsonParser::parse(payload);
        if (!theme || theme->type != JsonNode::Type::Object || theme->objectProperties.empty()) {
            // The theme is not there any more.
            //
            // The extension that offered it may have been uninstalled while
            // the editor was closed. The editor falls back to the built-in
            // colours and to the built-in icons, and the choice is put back
            // to "default", so that the editor does not look for a theme
            // that is not there on the next start.
            std::cerr << "[VSCodeProtocol] The theme '" << wanted
                      << "' is not there: the built-in one is used\n";
            keepTheChoice("default");
            emitToUi(icons ? "icon_theme/load" : "theme/load", makeNull());
            return;
        }
        keepTheChoice(wanted);
        emitToUi(icons ? "icon_theme/load" : "theme/load", theme);
        return;
    }

    if (method == "command/execute") {
        std::string command;
        if (params && params->type == JsonNode::Type::Object) {
            auto cmdNode = params->get("command");
            if (cmdNode && cmdNode->type == JsonNode::Type::String) {
                command = std::string(cmdNode->stringValue.data(), cmdNode->stringValue.length());
            }
        }
        if (command.empty()) return;

        // Extension-contributed commands are executed by the extension host.
        auto args = makeArray();
        args->arrayElements.push_back(makeString(command));
        sendRequest(proxy::Ext::ExtHostCommands, "$executeContributedCommand", args,
            [command](const std::shared_ptr<JsonNode>&) {
                std::cout << "[VSCodeProtocol] Command executed: " << command << "\n";
            },
            [command](const std::string& err, const std::string&) {
                std::cerr << "[VSCodeProtocol] Command '" << command << "' failed: " << err << "\n";
            });
        return;
    }

    if (method == "webviewView/resolve") {
        // The page opens a view that an extension gives with a page of its
        // own. The core asks the extension for the words of that page.
        std::string viewId;
        std::string pageId;
        if (params && params->type == JsonNode::Type::Object) {
            if (auto view = params->get("viewId");
                view && view->type == JsonNode::Type::String) {
                viewId = std::string(view->stringValue);
            }
            if (auto page = params->get("webviewId");
                page && page->type == JsonNode::Type::String) {
                pageId = std::string(page->stringValue);
            }
        }
        if (viewId.empty() || pageId.empty()) return;
        m_webviews.resolveView(viewId, pageId);
        return;
    }

    if (method == "webview/receiveMessage") {
        // The page of a webview sends a message to the extension that gave
        // it. The core carries the message over.
        std::string pageId;
        std::shared_ptr<JsonNode> message;
        if (params && params->type == JsonNode::Type::Object) {
            if (auto id = params->get("id");
                id && id->type == JsonNode::Type::String) {
                pageId = std::string(id->stringValue);
            }
            message = params->get("message");
        }
        if (pageId.empty()) return;
        m_webviews.receiveMessage(pageId, message);
        return;
    }

    if (method == "quickinput/answer") {
        // The user chose something in a picker of an extension. The core
        // gives the answer to the extension that is waiting for it.
        int session = -1;
        if (params && params->type == JsonNode::Type::Object) {
            auto id = params->get("id");
            if (id && id->type == JsonNode::Type::Number) {
                session = static_cast<int>(id->numberValue);
            }
        }
        if (session < 0) {
            std::cerr << "[VSCodeProtocol] The page answered a picker that has no number\n";
            return;
        }
        m_quickInput.answer(session, params);
        return;
    }

    // Anything else is surfaced to the UI so the frontend can react to it.
    auto ev = makeObject();
    setProp(ev, "params", params ? params : makeNull());
    emitToUi(method, ev);
}

// -----------------------------------------------------------------------------
// Handler table
//
// Key format: "<ShapeName>.<method>" where ShapeName is the VS Code proxy
// identifier (see VsCodeProxyIds.generated.h).
// -----------------------------------------------------------------------------

void VSCodeProtocol::registerHandlers() {
    using HR = HandlerResult;

    // --- MainThreadLanguageModelTools -----------------------------------------
    // The host iterates the returned list, so it must be an array -- returning
    // `null` makes the host throw and the error surfaces as an unexpected
    // error inside the extension host.
    m_handlers["MainThreadLanguageModelTools.$getTools"] = [](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeArray());
    };

    // --- MainThreadCommands ----------------------------------------------------
    m_handlers["MainThreadCommands.$registerCommand"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        std::string id = argString(args, 0);
        if (std::find(m_registeredCommands.begin(), m_registeredCommands.end(), id) == m_registeredCommands.end()) {
            m_registeredCommands.push_back(id);
        }
        auto ev = makeObject();
        setProp(ev, "command", makeString(id));
        emitToUi("commands/registered", ev);
        return okResult();
    };

    m_handlers["MainThreadCommands.$unregisterCommand"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        std::string id = argString(args, 0);
        m_registeredCommands.erase(
            std::remove(m_registeredCommands.begin(), m_registeredCommands.end(), id),
            m_registeredCommands.end());
        auto ev = makeObject();
        setProp(ev, "command", makeString(id));
        emitToUi("commands/unregistered", ev);
        return okResult();
    };

    m_handlers["MainThreadCommands.$fireCommandActivationEvent"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "command", makeString(argString(args, 0)));
        return okResult(ev);
    };

    m_handlers["MainThreadCommands.$executeCommand"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        // The renderer owns command execution; surface it to the UI. The result
        // is not round-tripped through this channel yet.
        auto ev = makeObject();
        setProp(ev, "command", makeString(argString(args, 0)));
        setProp(ev, "args", argAt(args, 1) ? argAt(args, 1) : makeArray());
        emitToUi("commands/execute", ev);
        return okResult();
    };

    m_handlers["MainThreadCommands.$getCommands"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        auto arr = makeArray();
        for (const auto& id : m_registeredCommands) {
            arr->arrayElements.push_back(makeString(id));
        }
        return okResult(arr);
    };

    // --- MainThreadExtensionService --------------------------------------------
    m_handlers["MainThreadExtensionService.$getExtension"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(); // undefined -- the host falls back to its own registry
    };

    m_handlers["MainThreadExtensionService.$activateExtension"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadExtensionService.$onWillActivateExtension"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadExtensionService.$onDidActivateExtension"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadExtensionService.$onExtensionRuntimeError"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        std::string extId = argString(args, 0);
        auto errNode = argAt(args, 1);
        std::string message;
        if (errNode && errNode->type == JsonNode::Type::Object) {
            auto m = errNode->get("message");
            if (m && m->type == JsonNode::Type::String) {
                message = std::string(m->stringValue.data(), m->stringValue.length());
            }
        }
        std::cerr << "[ExtensionRuntimeError] " << extId << ": " << message << "\n";
        auto ev = makeObject();
        setProp(ev, "extensionId", makeString(extId));
        setProp(ev, "message", makeString(message));
        emitToUi("extensions/runtime-error", ev);
        return okResult();
    };

    m_handlers["MainThreadExtensionService.$onExtensionActivationError"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        std::string extId = argString(args, 0);
        auto errNode = argAt(args, 1);
        std::string message;
        if (errNode && errNode->type == JsonNode::Type::Object) {
            auto m = errNode->get("message");
            if (m && m->type == JsonNode::Type::String) {
                message = std::string(m->stringValue.data(), m->stringValue.length());
            }
        }
        std::cerr << "[ExtensionActivationError] " << extId << ": " << message << "\n";
        auto ev = makeObject();
        setProp(ev, "extensionId", makeString(extId));
        setProp(ev, "message", makeString(message));
        emitToUi("extensions/activation-error", ev);
        return okResult();
    };

    m_handlers["MainThreadExtensionService.$setPerformanceMarks"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadExtensionService.$asBrowserUri"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        // Vrutti is a desktop app: a file URI is already browser-addressable.
        auto uri = argAt(args, 0);
        return okResult(uri ? uri : makeNull());
    };

    // --- MainThreadErrors ------------------------------------------------------
    m_handlers["MainThreadErrors.$onUnexpectedError"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto errNode = argAt(args, 0);
        std::string message;
        if (errNode && errNode->type == JsonNode::Type::Object) {
            auto m = errNode->get("message");
            if (m && m->type == JsonNode::Type::String) {
                message = std::string(m->stringValue.data(), m->stringValue.length());
            }
        }
        std::cerr << "[ExtensionHostError] " << message << "\n";
        auto ev = makeObject();
        setProp(ev, "message", makeString(message));
        emitToUi("extensions/unexpected-error", ev);
        return okResult();
    };

    // --- MainThreadMessageService ---------------------------------------------
    //
    // The message of an extension waits for the answer of the user: the
    // page shows the words of it with the buttons of it, and the number of
    // the pressed button comes back as the answer of the call. A message
    // that the page never answers is given up on after a minute, so the
    // calling extension does not wait for ever.
    setAsyncHandler("MainThreadMessageService", "$showMessage",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            (void)fail;
            // severity: 1=Error 2=Warning 3=Info
            const long long reqId = ++m_messageCounter;

            auto ev = makeObject();
            setProp(ev, "severity", makeNumber(argNumber(args, 0)));
            setProp(ev, "message", makeString(argString(args, 1)));
            setProp(ev, "reqId", makeNumber(static_cast<double>(reqId)));
            setProp(ev, "commands", argAt(args, 3) ? argAt(args, 3) : makeArray());
            emitToUi("window/showMessage", ev);

            {
                std::lock_guard<std::mutex> lock(m_pendingMessagesMutex);
                m_pendingMessages[reqId] = reply;
            }

            std::thread([this, reqId]() {
                std::this_thread::sleep_for(std::chrono::seconds(60));
                std::function<void(const std::shared_ptr<JsonNode>&)> reply;
                {
                    std::lock_guard<std::mutex> lock(m_pendingMessagesMutex);
                    auto it = m_pendingMessages.find(reqId);
                    if (it == m_pendingMessages.end()) return;
                    reply = it->second;
                    m_pendingMessages.erase(it);
                }
                // Nothing was chosen: the host turns an empty answer into
                // "the message was closed".
                reply(makeNull());
            }).detach();
        });

    // --- MainThreadOutputService -----------------------------------------------
    //
    // The output channels of the extensions. The host writes the words of a
    // channel into a file and says how far it wrote; the core reads what the
    // page has not seen yet and carries the words to the view of the output.
    m_handlers["MainThreadOutputService.$register"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        const std::string label = argString(args, 0);
        const std::string path = uriToPath(argAt(args, 1));
        const std::string extensionId = argString(args, 3);

        OutputChannel channel;
        channel.label = label.empty() ? "Extension" : label;
        channel.path = path;
        const std::string id = "output-" + std::to_string(++m_outputChannelCounter);
        m_outputChannels[id] = channel;

        auto ev = makeObject();
        setProp(ev, "id", makeString(id));
        setProp(ev, "channel", makeString(channel.label));
        setProp(ev, "extensionId", makeString(extensionId));
        emitToUi("output/channel", ev);

        // The host keeps the id and uses it for the calls that follow.
        return okResult(makeString(id));
    };

    m_handlers["MainThreadOutputService.$update"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        const std::string id = argString(args, 0);
        const int mode = static_cast<int>(argNumber(args, 1));
        auto tillNode = argAt(args, 2);
        const bool hasTill = tillNode && tillNode->type == JsonNode::Type::Number;
        emitOutputUpdate(id, mode, hasTill ? static_cast<long long>(tillNode->numberValue) : 0, hasTill);
        return okResult();
    };

    m_handlers["MainThreadOutputService.$reveal"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto it = m_outputChannels.find(argString(args, 0));
        if (it == m_outputChannels.end()) return okResult();
        auto ev = makeObject();
        setProp(ev, "channel", makeString(it->second.label));
        emitToUi("output/reveal", ev);
        return okResult();
    };

    m_handlers["MainThreadOutputService.$close"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        // The view of the page keeps the words of a channel until the
        // channel is disposed of; closing changes nothing on the page.
        return okResult();
    };

    m_handlers["MainThreadOutputService.$dispose"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto it = m_outputChannels.find(argString(args, 0));
        if (it != m_outputChannels.end()) {
            auto ev = makeObject();
            setProp(ev, "channel", makeString(it->second.label));
            emitToUi("output/dispose", ev);
            m_outputChannels.erase(it);
        }
        return okResult();
    };

    // --- MainThreadDiagnostics --------------------------------------------------
    //
    // The collections of the diagnostics of the extensions. The host sends
    // the markers of a collection in groups of one file, and the page
    // replaces the markers of exactly those files. A marker of the host
    // counts its lines from one and its severity in powers of two; the page
    // counts its lines from zero and its severity from zero, so the core
    // translates the one into the other.
    m_handlers["MainThreadDiagnostics.$changeMany"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        const std::string owner = argString(args, 0);
        auto entries = argAt(args, 1);
        if (!owner.empty() && entries && entries->type == JsonNode::Type::Array) {
            auto out = makeArray();
            for (const auto& entry : entries->arrayElements) {
                // One entry is a pair: the URI of a file and the markers of
                // it. A pair whose markers are missing empties the file.
                if (!entry || entry->type != JsonNode::Type::Array || entry->arrayElements.size() < 2) continue;
                auto uriNode = entry->arrayElements[0];
                auto markers = entry->arrayElements[1];

                const std::string scheme = uriScheme(uriNode);
                const std::string path = uriPathOf(uriNode);
                if (scheme.empty() || path.empty()) continue;
                const std::string uriText = scheme + "://" + path;

                auto diagnostics = makeArray();
                if (markers && markers->type == JsonNode::Type::Array) {
                    for (const auto& marker : markers->arrayElements) {
                        if (!marker || marker->type != JsonNode::Type::Object) continue;

                        // The severity of a marker: 8 is an error, 4 a
                        // warning, 2 the news, 1 a hint. The page counts
                        // from zero.
                        int severity = 2;
                        auto sevNode = marker->get("severity");
                        if (sevNode && sevNode->type == JsonNode::Type::Number) {
                            switch (static_cast<int>(sevNode->numberValue)) {
                                case 8: severity = 0; break;
                                case 4: severity = 1; break;
                                case 2: severity = 2; break;
                                case 1: severity = 3; break;
                                default: severity = 2; break;
                            }
                        }

                        auto diagnostic = makeObject();
                        setProp(diagnostic, "severity", makeNumber(severity));
                        setProp(diagnostic, "message", makeString(textField(marker, "message")));
                        auto source = marker->get("source");
                        if (source && source->type == JsonNode::Type::String) {
                            setProp(diagnostic, "source", makeString(std::string(source->stringValue.data(), source->stringValue.length())));
                        }
                        auto code = marker->get("code");
                        if (code && code->type == JsonNode::Type::String) {
                            setProp(diagnostic, "code", makeString(std::string(code->stringValue.data(), code->stringValue.length())));
                        }

                        auto range = makeObject();
                        auto start = makeObject();
                        setProp(start, "line", makeNumber(numberField(marker, "startLineNumber", 1) - 1));
                        setProp(start, "character", makeNumber(numberField(marker, "startColumn", 1) - 1));
                        auto end = makeObject();
                        setProp(end, "line", makeNumber(numberField(marker, "endLineNumber", 1) - 1));
                        setProp(end, "character", makeNumber(numberField(marker, "endColumn", 1) - 1));
                        setProp(range, "start", start);
                        setProp(range, "end", end);
                        setProp(diagnostic, "range", range);

                        diagnostics->arrayElements.push_back(diagnostic);
                    }
                }

                auto entryOut = makeObject();
                setProp(entryOut, "uri", makeString(uriText));
                setProp(entryOut, "diagnostics", diagnostics);
                out->arrayElements.push_back(entryOut);
            }

            auto ev = makeObject();
            setProp(ev, "collection", makeString(owner));
            setProp(ev, "entries", out);
            emitToUi("languages/diagnostics", ev);
        }
        return okResult();
    };

    m_handlers["MainThreadDiagnostics.$clear"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        const std::string owner = argString(args, 0);
        if (!owner.empty()) {
            auto ev = makeObject();
            setProp(ev, "collection", makeString(owner));
            emitToUi("languages/diagnostics/clear", ev);
        }
        return okResult();
    };

    // --- MainThreadLanguageFeatures ---------------------------------------------
    //
    // The features of the language that an extension brings. The host keeps
    // the providers and gives a handle for every one of them; the handles
    // are what the core sends back when the page asks for the words of a
    // feature at a place in a file.
    m_handlers["MainThreadLanguageFeatures.$registerHoverProvider"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto handleNode = argAt(args, 0);
        if (handleNode && handleNode->type == JsonNode::Type::Number) {
            m_hoverProviders.push_back(static_cast<long long>(handleNode->numberValue));
        }
        return okResult();
    };

    m_handlers["MainThreadLanguageFeatures.$registerCompletionsProvider"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto handleNode = argAt(args, 0);
        if (!handleNode || handleNode->type != JsonNode::Type::Number) return okResult();
        const long long handle = static_cast<long long>(handleNode->numberValue);
        m_completionProviders.push_back(handle);

        std::vector<std::string> triggers;
        auto triggerNodes = argAt(args, 2);
        if (triggerNodes && triggerNodes->type == JsonNode::Type::Array) {
            for (const auto& trigger : triggerNodes->arrayElements) {
                if (trigger && trigger->type == JsonNode::Type::String) {
                    triggers.push_back(std::string(trigger->stringValue.data(), trigger->stringValue.length()));
                }
            }
        }
        m_completionTriggerCharacters[handle] = triggers;
        return okResult();
    };

    // An extension that goes away takes its providers with it.
    m_handlers["MainThreadLanguageFeatures.$unregister"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto handleNode = argAt(args, 0);
        if (!handleNode || handleNode->type != JsonNode::Type::Number) return okResult();
        const long long handle = static_cast<long long>(handleNode->numberValue);
        m_hoverProviders.erase(std::remove(m_hoverProviders.begin(), m_hoverProviders.end(), handle), m_hoverProviders.end());
        m_completionProviders.erase(std::remove(m_completionProviders.begin(), m_completionProviders.end(), handle), m_completionProviders.end());
        m_completionTriggerCharacters.erase(handle);
        return okResult();
    };

    // --- MainThreadProgress ------------------------------------------------------
    //
    // A long piece of work that an extension runs: the page says on the bar
    // of the status what is going on until the work is done. The words of
    // the progress are carried as they are; nothing here waits for the page.
    m_handlers["MainThreadProgress.$startProgress"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "handle", makeNumber(argNumber(args, 0)));
        setProp(ev, "title", makeString(textField(argAt(args, 1), "title")));
        emitToUi("progress/start", ev);
        return okResult();
    };

    m_handlers["MainThreadProgress.$progressReport"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "handle", makeNumber(argNumber(args, 0)));
        setProp(ev, "message", makeString(textField(argAt(args, 1), "message")));
        emitToUi("progress/report", ev);
        return okResult();
    };

    m_handlers["MainThreadProgress.$progressEnd"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "handle", makeNumber(argNumber(args, 0)));
        emitToUi("progress/end", ev);
        return okResult();
    };

    // --- MainThreadWebviewViews ------------------------------------------------
    //
    // The views that the extensions give with a page of their own.
    //
    // The extension tells the core that it gives the view, and the core
    // remembers it. When the page asks for the view, the core asks the
    // extension for the words of the page.
    m_handlers["MainThreadWebviewViews.$registerWebviewViewProvider"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            const std::string viewType = argString(args, 1);
            if (viewType.empty()) return okResult();

            // The name of the extension is in the first argument.
            std::string extensionId;
            if (auto extension = argAt(args, 0);
                extension && extension->type == JsonNode::Type::Object) {
                if (auto id = extension->get("id");
                    id && id->type == JsonNode::Type::Object) {
                    if (auto value = id->get("value");
                        value && value->type == JsonNode::Type::String) {
                        extensionId = std::string(value->stringValue);
                    }
                }
            }

            m_webviews.registerViewProvider(viewType, extensionId);
            std::cout << "[Webview] the extension '" << extensionId
                      << "' gives the view '" << viewType << "'\n";
            return okResult();
        };

    m_handlers["MainThreadWebviewViews.$unregisterWebviewViewProvider"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.unregisterViewProvider(argString(args, 0));
            return okResult();
        };

    m_handlers["MainThreadWebviewViews.$setWebviewViewTitle"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.setViewTitle(argString(args, 0), argString(args, 1));
            return okResult();
        };

    m_handlers["MainThreadWebviewViews.$setWebviewViewDescription"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.setViewDescription(argString(args, 0), argString(args, 1));
            return okResult();
        };

    m_handlers["MainThreadWebviewViews.$setWebviewViewBadge"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.setViewBadge(argString(args, 0), argAt(args, 1));
            return okResult();
        };

    m_handlers["MainThreadWebviewViews.$show"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.showView(argString(args, 0), argBool(args, 1));
            return okResult();
        };

    // --- MainThreadWebviews ----------------------------------------------------
    //
    // The words of the pages that the extensions show.
    m_handlers["MainThreadWebviews.$setHtml"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.setHtml(argString(args, 0), argString(args, 1));
            return okResult();
        };

    m_handlers["MainThreadWebviews.$setOptions"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.setOptions(argString(args, 0), argAt(args, 1));
            return okResult();
        };

    m_handlers["MainThreadWebviews.$postMessage"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            m_webviews.postMessage(argString(args, 0), argString(args, 1));
            return okResult(makeBool(true));
        };

    // --- MainThreadStatusBar ---------------------------------------------------
    m_handlers["MainThreadStatusBar.$setEntry"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        std::string id = argString(args, 0);
        auto entry = makeObject();
        setProp(entry, "id", makeString(id));
        setProp(entry, "statusId", makeString(argString(args, 1)));
        setProp(entry, "extensionId", makeString(argString(args, 2)));
        setProp(entry, "name", makeString(argString(args, 3)));
        setProp(entry, "text", makeString(argString(args, 4)));
        setProp(entry, "tooltip", argAt(args, 5) ? argAt(args, 5) : makeNull());
        setProp(entry, "command", argAt(args, 7) ? argAt(args, 7) : makeNull());
        setProp(entry, "alignLeft", makeBool(argBool(args, 10)));
        setProp(entry, "priority", argAt(args, 11) ? argAt(args, 11) : makeNull());
        m_statusBarEntries[id] = entry;

        auto ev = makeObject();
        setProp(ev, "entry", entry);
        emitToUi("statusbar/setEntry", ev);
        return okResult();
    };

    m_handlers["MainThreadStatusBar.$disposeEntry"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        std::string id = argString(args, 0);
        m_statusBarEntries.erase(id);
        auto ev = makeObject();
        setProp(ev, "id", makeString(id));
        emitToUi("statusbar/disposeEntry", ev);
        return okResult();
    };

    // --- MainThreadWindow ------------------------------------------------------
    m_handlers["MainThreadWindow.$getInitialState"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        auto state = makeObject();
        setProp(state, "isFocused", makeBool(true));
        setProp(state, "isActive", makeBool(true));
        return okResult(state);
    };

    m_handlers["MainThreadWindow.$openUri"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "uri", argAt(args, 0) ? argAt(args, 0) : makeNull());
        emitToUi("window/openUri", ev);
        return okResult(makeBool(false));
    };

    m_handlers["MainThreadWindow.$asExternalUri"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto uri = argAt(args, 0);
        return okResult(uri ? uri : makeNull());
    };

    // --- MainThreadWorkspace ----------------------------------------------------
    m_handlers["MainThreadWorkspace.$save"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto uri = argAt(args, 0);
        std::string path = uriToPath(uri);
        if (path.empty()) return okResult();
        auto ev = makeObject();
        setProp(ev, "uri", uri ? uri : makeNull());
        setProp(ev, "path", makeString(path));
        emitToUi("workspace/save", ev);
        return okResult(uri ? uri : makeNull());
    };

    m_handlers["MainThreadWorkspace.$saveAll"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        emitToUi("workspace/saveAll", makeObject());
        return okResult(makeBool(true));
    };

    m_handlers["MainThreadWorkspace.$checkExists"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeBool(false));
    };

    m_handlers["MainThreadWorkspace.$startFileSearch"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(); // null -> no results
    };

    m_handlers["MainThreadWorkspace.$startTextSearch"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(); // null -> no results
    };

    m_handlers["MainThreadWorkspace.$updateWorkspaceFolders"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$resolveProxy"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$lookupAuthorization"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$lookupKerberosAuthorization"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$loadCertificates"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeArray());
    };

    m_handlers["MainThreadWorkspace.$requestResourceTrust"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeBool(true));
    };

    m_handlers["MainThreadWorkspace.$requestWorkspaceTrust"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeBool(true));
    };

    m_handlers["MainThreadWorkspace.$isResourceTrusted"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeBool(true));
    };

    m_handlers["MainThreadWorkspace.$registerEditSessionIdentityProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$unregisterEditSessionIdentityProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$registerCanonicalUriProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$unregisterCanonicalUriProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadWorkspace.$resolveDecoding"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        auto res = makeObject();
        setProp(res, "preferredEncoding", makeString("utf8"));
        setProp(res, "guessEncoding", makeBool(false));
        setProp(res, "candidateGuessEncodings", makeArray());
        return okResult(res);
    };

    m_handlers["MainThreadWorkspace.$validateDetectedEncoding"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        return okResult(makeString(argString(args, 1)));
    };

    m_handlers["MainThreadWorkspace.$resolveEncoding"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        auto res = makeObject();
        setProp(res, "encoding", makeString("utf8"));
        setProp(res, "addBOM", makeBool(false));
        return okResult(res);
    };

    // --- MainThreadConfiguration ------------------------------------------------
    m_handlers["MainThreadConfiguration.$updateConfigurationOption"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "key", makeString(argString(args, 1)));
        setProp(ev, "value", argAt(args, 2) ? argAt(args, 2) : makeNull());
        emitToUi("configuration/update", ev);
        return okResult();
    };

    m_handlers["MainThreadConfiguration.$removeConfigurationOption"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "key", makeString(argString(args, 1)));
        emitToUi("configuration/remove", ev);
        return okResult();
    };

    // --- MainThreadTelemetry ----------------------------------------------------
    m_handlers["MainThreadTelemetry.$publicLog"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTelemetry.$publicLog2"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTelemetry.$setExperimentProperty"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    // --- MainThreadLogger -------------------------------------------------------
    m_handlers["MainThreadLogger.$log"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto messages = argAt(args, 1);
        if (messages && messages->type == JsonNode::Type::Array) {
            for (const auto& entry : messages->arrayElements) {
                if (!entry || entry->type != JsonNode::Type::Array || entry->arrayElements.size() < 2) continue;
                auto level = entry->arrayElements[0];
                auto text = entry->arrayElements[1];
                if (text && text->type == JsonNode::Type::String) {
                    std::cout << "[ExtHostLog] "
                              << std::string(text->stringValue.data(), text->stringValue.length())
                              << "\n";
                }
            }
        }
        return okResult();
    };

    m_handlers["MainThreadLogger.$flush"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadLogger.$createLogger"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadLogger.$registerLogger"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadLogger.$deregisterLogger"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadLogger.$setVisibility"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    // --- MainThreadTerminalService ---------------------------------------------
    m_handlers["MainThreadTerminalService.$createTerminal"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "extHostTerminalId", makeString(argString(args, 0)));
        setProp(ev, "config", argAt(args, 1) ? argAt(args, 1) : makeNull());
        emitToUi("terminal/create", ev);
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$dispose"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "id", argAt(args, 0) ? argAt(args, 0) : makeNull());
        emitToUi("terminal/dispose", ev);
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$hide"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$show"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$sendText"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        auto ev = makeObject();
        setProp(ev, "id", argAt(args, 0) ? argAt(args, 0) : makeNull());
        setProp(ev, "text", makeString(argString(args, 1)));
        setProp(ev, "shouldExecute", makeBool(argBool(args, 2)));
        emitToUi("terminal/sendText", ev);
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$registerProcessSupport"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$registerProfileProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$unregisterProfileProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$registerCompletionProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$unregisterCompletionProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$registerQuickFixProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$unregisterQuickFixProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$setEnvironmentVariableCollection"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$startSendingDataEvents"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$stopSendingDataEvents"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$startSendingCommandEvents"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$stopSendingCommandEvents"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$startLinkProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    m_handlers["MainThreadTerminalService.$stopLinkProvider"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    // --- MainThreadQuickOpen ----------------------------------------------------
    //
    // The pickers of the extensions:
    //
    //     vscode.window.showQuickPick(items)   -> $show, $setItems, $setError
    //     vscode.window.showInputBox(options)  -> $input
    //
    // The core cannot show them itself -- the page of the editor is what the
    // user sees -- so the core asks the page and waits for the answer of the
    // page. The calls are therefore answered later.
    //
    // The answer of a quick pick is the number of the thing that was chosen,
    // the numbers of the things when more than one of them may be chosen at
    // the same time, and nothing at all when the user chose nothing.

    setAsyncHandler("MainThreadQuickOpen", "$show",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            (void)fail;
            const int instance = static_cast<int>(argNumber(args, 0));
            auto options = argAt(args, 1);

            QuickInputService::Options picker;
            picker.title = textField(options, "title");
            picker.placeHolder = textField(options, "placeHolder");
            picker.prompt = textField(options, "prompt");
            picker.canPickMany = optionBool(options, "canPickMany", false);
            picker.matchOnDescription = optionBool(options, "matchOnDescription", true);
            picker.matchOnDetail = optionBool(options, "matchOnDetail", true);

            m_quickInput.showQuickPick(instance, picker,
                [reply](const QuickInputService::Pick& pick) {
                    if (pick.cancelled) {
                        // Nothing was chosen. The host turns an empty answer
                        // into "the user chose nothing".
                        reply(nullptr);
                        return;
                    }
                    if (!pick.indexes.empty()) {
                        auto many = makeArray();
                        for (int index : pick.indexes) {
                            many->arrayElements.push_back(makeNumber(index));
                        }
                        reply(many);
                        return;
                    }
                    reply(makeNumber(pick.index));
                });
        });

    m_handlers["MainThreadQuickOpen.$setItems"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        const int instance = static_cast<int>(argNumber(args, 0));
        m_quickInput.setItems(instance, argAt(args, 1));
        return okResult();
    };

    m_handlers["MainThreadQuickOpen.$setError"] = [this](const std::shared_ptr<JsonNode>& args) -> HR {
        const int instance = static_cast<int>(argNumber(args, 0));
        m_quickInput.setError(instance, textField(argAt(args, 1), "message"));
        return okResult();
    };

    setAsyncHandler("MainThreadQuickOpen", "$input",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            (void)fail;
            auto options = argAt(args, 0);

            QuickInputService::Options box;
            box.title = textField(options, "title");
            box.placeHolder = textField(options, "placeHolder");
            box.prompt = textField(options, "prompt");
            box.value = textField(options, "value");
            box.password = optionBool(options, "password", false);

            m_quickInput.showInput(box,
                [reply](const QuickInputService::Input& input) {
                    if (input.cancelled) {
                        // The box was closed without anything in it.
                        reply(nullptr);
                        return;
                    }
                    reply(makeString(input.text));
                });
        });

    // --- MainThreadClipboard ----------------------------------------------------
    m_handlers["MainThreadClipboard.$readText"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult(makeString(""));
    };

    m_handlers["MainThreadClipboard.$writeText"] = [this](const std::shared_ptr<JsonNode>&) -> HR {
        return okResult();
    };

    // --- MainThreadDocuments ----------------------------------------------------
    //
    // The document surface: the way an extension opens, creates and saves a
    // text document.
    //
    // The text of a document lives in the core. The extension host keeps its
    // own mirror of it, and that mirror is fed by the delta of
    // `ExtHostDocumentsAndEditors.$acceptDocumentsAndEditorsDelta`.
    //
    // The delta is sent *before* the call is answered, because the host
    // resolves `workspace.openTextDocument()` only when the document is in
    // its mirror. The calls are therefore answered later.

    setAsyncHandler("MainThreadDocuments", "$tryOpenDocument",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uriNode = argAt(args, 0);
            if (!uriNode || uriNode->type != JsonNode::Type::Object) {
                fail("Invalid uri. Scheme and authority or path must be set.", "Error");
                return;
            }

            const std::string scheme = uriScheme(uriNode);
            const std::string uriPath = uriPathOf(uriNode);
            if (scheme.empty() || uriPath.empty()) {
                fail("Invalid uri. Scheme and authority or path must be set.", "Error");
                return;
            }

            const std::string encoding = optionString(argAt(args, 1), "encoding", "");
            const std::string key = scheme + ":" + uriPath;

            if (scheme == "untitled") {
                // An untitled document only exists in memory. It has to be
                // known already, there is no file to read.
                vrutti::core::editor::Document document;
                if (!m_documents.get(key, document)) {
                    fail("cannot open " + key + ". Detail: the document does not exist", "Error");
                    return;
                }
            } else {
                vrutti::core::editor::Document document;
                std::string error;
                std::string errorCode;
                if (!m_documents.openFile(uriPath, uriToPath(uriNode), encoding,
                                          document, error, errorCode)) {
                    fail("cannot open " + key + ". Detail: " + error, "Error");
                    return;
                }
            }

            publishDocument(key, uriNode,
                [reply, fail, uriNode](bool ok, const std::string& message) {
                    if (!ok) {
                        // The host already knows the document. That is not a
                        // failure: the document is open and the host has it.
                        if (message.find("already exists") != std::string::npos) {
                            reply(uriNode);
                            return;
                        }
                        fail(message, "Error");
                        return;
                    }
                    reply(uriNode);
                });
        });

    setAsyncHandler("MainThreadDocuments", "$tryCreateDocument",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto options = argAt(args, 0);
            const std::string language = optionString(options, "language", "plaintext");
            const std::string content = optionString(options, "content", "");
            const std::string encoding = optionString(options, "encoding", "utf8");

            const auto document = m_documents.createUntitled(language, content, encoding);
            const std::string key = document.key();

            auto uri = makeObject();
            setProp(uri, "scheme", makeString(document.scheme));
            setProp(uri, "path", makeString(document.uriPath));

            publishDocument(key, uri,
                [reply, fail, uri](bool ok, const std::string& message) {
                    if (!ok) {
                        fail(message, "Error");
                        return;
                    }
                    reply(uri);
                });
        });

    setAsyncHandler("MainThreadDocuments", "$trySaveDocument",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uriNode = argAt(args, 0);
            if (!uriNode || uriNode->type != JsonNode::Type::Object) {
                fail("Invalid uri.", "Error");
                return;
            }

            const std::string key = uriScheme(uriNode) + ":" + uriPathOf(uriNode);

            vrutti::core::editor::Document document;
            if (!m_documents.get(key, document)) {
                // There is nothing to save. The answer is false, not an
                // error: the document is simply not open.
                reply(makeBool(false));
                return;
            }

            if (document.fsPath.empty()) {
                // An untitled document has no file yet. The interface is told
                // about it, and the answer is false: nothing was written.
                auto event = makeObject();
                setProp(event, "uri", uriNode);
                emitToUi("documents/saveAs", event);
                reply(makeBool(false));
                return;
            }

            std::string error;
            std::string errorCode;
            if (!m_documents.save(key, error, errorCode)) {
                fail("cannot save " + key + ". Detail: " + error, "Error");
                return;
            }

            // The host has to learn that the document is no longer dirty.
            auto hostArgs = makeArray();
            hostArgs->arrayElements.push_back(uriNode);
            sendRequest("ExtHostDocuments", "$acceptModelSaved", hostArgs, nullptr,
                [](const std::string& message, const std::string&) {
                    std::cerr << "[VSCodeProtocol] the host did not accept the save: "
                              << message << std::endl;
                });

            reply(makeBool(true));
        });

    // --- MainThreadFileSystem ---------------------------------------------------
    //
    // This is the `vscode.workspace.fs` surface: the way an extension reads
    // and writes a file. The extension host calls these actors when an
    // extension uses `workspace.fs`.
    //
    // The `file:` scheme is served by the core. A scheme that an extension
    // registered is served by that extension: the call is forwarded to the
    // extension host, which knows the provider.
    //
    // The calls are answered later, because the answer of a provider comes
    // from the extension host itself.

    m_handlers["MainThreadFileSystem.$registerFileSystemProvider"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            const int handle = static_cast<int>(argNumber(args, 0));
            const std::string scheme = argString(args, 1);
            if (!scheme.empty()) {
                m_fsProviders[scheme] = handle;
                m_fsProviderSchemes[handle] = scheme;
            }
            return okResult();
        };

    m_handlers["MainThreadFileSystem.$unregisterProvider"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            const int handle = static_cast<int>(argNumber(args, 0));
            auto it = m_fsProviderSchemes.find(handle);
            if (it != m_fsProviderSchemes.end()) {
                m_fsProviders.erase(it->second);
                m_fsProviderSchemes.erase(it);
            }
            return okResult();
        };

    m_handlers["MainThreadFileSystem.$onFileSystemChange"] =
        [this](const std::shared_ptr<JsonNode>& args) -> HR {
            // The changes are published to the UI, so an open editor can pick
            // up a file that an extension changed.
            auto changes = argAt(args, 1);
            emitToUi("files/changed", changes ? changes : makeArray());
            return okResult();
        };

    m_handlers["MainThreadFileSystem.$ensureActivation"] =
        [this](const std::shared_ptr<JsonNode>&) -> HR {
            // The extension that owns the provider is already running: it is
            // the one that called this method.
            return okResult();
        };

    // $stat(uri) -> IStat
    setAsyncHandler("MainThreadFileSystem", "$stat",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uri = argAt(args, 0);
            const int provider = providerForUri(uri);
            if (provider >= 0) {
                forwardToProvider(provider, "$stat", { uri }, reply, fail);
                return;
            }

            const std::string path = vrutti::core::fs::uriToNativePath(uri);
            if (path.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            vrutti::core::fs::FileStat stat;
            const auto result = m_fileService.stat(path, stat);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }

            auto answer = makeObject();
            setProp(answer, "type", makeNumber(stat.type));
            setProp(answer, "ctime", makeNumber(static_cast<double>(stat.ctime)));
            setProp(answer, "mtime", makeNumber(static_cast<double>(stat.mtime)));
            setProp(answer, "size", makeNumber(static_cast<double>(stat.size)));
            if (stat.permissions != 0) {
                setProp(answer, "permissions", makeNumber(stat.permissions));
            }
            reply(answer);
        });

    // $readdir(uri) -> [name, FileType][]
    setAsyncHandler("MainThreadFileSystem", "$readdir",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uri = argAt(args, 0);
            const int provider = providerForUri(uri);
            if (provider >= 0) {
                forwardToProvider(provider, "$readdir", { uri }, reply, fail);
                return;
            }

            const std::string path = vrutti::core::fs::uriToNativePath(uri);
            if (path.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            std::vector<vrutti::core::fs::DirectoryEntry> entries;
            const auto result = m_fileService.readDirectory(path, entries);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }

            auto answer = makeArray();
            for (const auto& entry : entries) {
                auto pair = makeArray();
                pair->arrayElements.push_back(makeString(entry.name));
                pair->arrayElements.push_back(makeNumber(entry.type));
                answer->arrayElements.push_back(pair);
            }
            reply(answer);
        });

    // $readFile(uri) -> VSBuffer
    setAsyncHandler("MainThreadFileSystem", "$readFile",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uri = argAt(args, 0);
            const int provider = providerForUri(uri);
            if (provider >= 0) {
                forwardToProvider(provider, "$readFile", { uri }, reply, fail);
                return;
            }

            const std::string path = vrutti::core::fs::uriToNativePath(uri);
            if (path.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            std::vector<uint8_t> content;
            const auto result = m_fileService.readFile(path, content);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }
            reply(IPCClient::encodeVSBuffer(content));
        });

    // $writeFile(uri, content) -> void
    setAsyncHandler("MainThreadFileSystem", "$writeFile",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uri = argAt(args, 0);
            auto content = argAt(args, 1);
            const int provider = providerForUri(uri);
            if (provider >= 0) {
                // The provider of an extension takes the options of the
                // write as well.
                auto options = makeObject();
                setProp(options, "create", makeBool(true));
                setProp(options, "overwrite", makeBool(true));
                forwardToProvider(provider, "$writeFile",
                                  { uri, content, options }, reply, fail);
                return;
            }

            const std::string path = vrutti::core::fs::uriToNativePath(uri);
            if (path.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            std::vector<uint8_t> bytes;
            if (!IPCClient::decodeVSBuffer(content, bytes)) {
                fail("the content of the file is not a binary payload", "Unavailable");
                return;
            }

            const auto result = m_fileService.writeFile(path, bytes);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }
            reply(makeNull());
        });

    // $mkdir(uri) -> void
    setAsyncHandler("MainThreadFileSystem", "$mkdir",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uri = argAt(args, 0);
            const int provider = providerForUri(uri);
            if (provider >= 0) {
                forwardToProvider(provider, "$mkdir", { uri }, reply, fail);
                return;
            }

            const std::string path = vrutti::core::fs::uriToNativePath(uri);
            if (path.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            const auto result = m_fileService.createDirectory(path);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }
            reply(makeNull());
        });

    // $delete(uri, options) -> void
    setAsyncHandler("MainThreadFileSystem", "$delete",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto uri = argAt(args, 0);
            auto options = argAt(args, 1);
            const int provider = providerForUri(uri);
            if (provider >= 0) {
                forwardToProvider(provider, "$delete", { uri, options }, reply, fail);
                return;
            }

            const std::string path = vrutti::core::fs::uriToNativePath(uri);
            if (path.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            const bool recursive = optionBool(options, "recursive");
            const auto result = m_fileService.remove(path, recursive);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }
            reply(makeNull());
        });

    // $rename(source, target, options) -> void
    setAsyncHandler("MainThreadFileSystem", "$rename",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto source = argAt(args, 0);
            auto target = argAt(args, 1);
            auto options = argAt(args, 2);
            const int provider = providerForUri(source);
            if (provider >= 0) {
                forwardToProvider(provider, "$rename",
                                  { source, target, options }, reply, fail);
                return;
            }

            const std::string from = vrutti::core::fs::uriToNativePath(source);
            const std::string to = vrutti::core::fs::uriToNativePath(target);
            if (from.empty() || to.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            const bool overwrite = optionBool(options, "overwrite");
            const auto result = m_fileService.rename(from, to, overwrite);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }
            reply(makeNull());
        });

    // $copy(source, target, options) -> void
    setAsyncHandler("MainThreadFileSystem", "$copy",
        [this](const std::shared_ptr<JsonNode>& args,
               std::function<void(const std::shared_ptr<JsonNode>&)> reply,
               std::function<void(const std::string&, const std::string&)> fail) {
            auto source = argAt(args, 0);
            auto target = argAt(args, 1);
            auto options = argAt(args, 2);
            const int provider = providerForUri(source);
            if (provider >= 0) {
                forwardToProvider(provider, "$copy",
                                  { source, target, options }, reply, fail);
                return;
            }

            const std::string from = vrutti::core::fs::uriToNativePath(source);
            const std::string to = vrutti::core::fs::uriToNativePath(target);
            if (from.empty() || to.empty()) {
                fail("no file system can serve this URI", "Unavailable");
                return;
            }

            const bool overwrite = optionBool(options, "overwrite");
            const auto result = m_fileService.copy(from, to, overwrite);
            if (!result.ok) {
                fail(result.errorMessage, result.errorCode);
                return;
            }
            reply(makeNull());
        });
}

// -----------------------------------------------------------------------------
// The file system
// -----------------------------------------------------------------------------

int VSCodeProtocol::providerForUri(const std::shared_ptr<JsonNode>& uri) const {
    const std::string scheme = uriScheme(uri);
    if (scheme.empty() || scheme == "file") return -1;
    auto it = m_fsProviders.find(scheme);
    if (it == m_fsProviders.end()) return -1;
    return it->second;
}

void VSCodeProtocol::forwardToProvider(
        int handle,
        const char* method,
        const std::vector<std::shared_ptr<JsonNode>>& args,
        const std::function<void(const std::shared_ptr<JsonNode>&)>& reply,
        const std::function<void(const std::string&, const std::string&)>& fail) {
    // The call on the `ExtHostFileSystem` actor takes the handle of the
    // provider as its first argument.
    auto callArgs = makeArray();
    callArgs->arrayElements.push_back(makeNumber(handle));
    for (const auto& arg : args) {
        callArgs->arrayElements.push_back(arg ? arg : makeNull());
    }

    sendRequest(proxy::Ext::ExtHostFileSystem, method, callArgs,
        [reply](const std::shared_ptr<JsonNode>& value) {
            reply(value ? value : makeNull());
        },
        [fail](const std::string& message, const std::string& name) {
            fail(message, name.empty() ? std::string("Unavailable") : name);
        });
}

// -----------------------------------------------------------------------------
// The documents
// -----------------------------------------------------------------------------

void VSCodeProtocol::publishDocument(const std::string& key,
                                     const std::shared_ptr<JsonNode>& uri,
                                     std::function<void(bool, const std::string&)> done) {
    vrutti::core::editor::Document document;
    if (!m_documents.get(key, document)) {
        done(false, "the document is not open");
        return;
    }

    // The delta of the document, in the shape of the upstream
    // `IModelAddedData`.
    auto data = makeObject();
    setProp(data, "uri", uri ? uri : makeNull());
    setProp(data, "versionId", makeNumber(static_cast<double>(document.versionId)));

    auto lines = makeArray();
    std::vector<std::string> lineTexts;
    vrutti::core::editor::DocumentStore::splitLines(document.content, document.eol, lineTexts);
    for (const auto& line : lineTexts) {
        lines->arrayElements.push_back(makeString(line));
    }
    setProp(data, "lines", lines);
    setProp(data, "EOL", makeString(document.eol));
    setProp(data, "languageId", makeString(document.languageId));
    setProp(data, "isDirty", makeBool(document.isDirty));
    setProp(data, "encoding", makeString(document.encoding));

    auto added = makeArray();
    added->arrayElements.push_back(data);

    auto delta = makeObject();
    setProp(delta, "addedDocuments", added);

    auto args = makeArray();
    args->arrayElements.push_back(delta);

    sendRequest(proxy::Ext::ExtHostDocumentsAndEditors, "$acceptDocumentsAndEditorsDelta", args,
        [this, done](const std::shared_ptr<JsonNode>&) {
            publishRemovedDocuments();
            done(true, "");
        },
        [done](const std::string& message, const std::string&) {
            done(false, message);
        });
}

void VSCodeProtocol::publishRemovedDocuments() {
    const auto evicted = m_documents.takeEvicted();
    if (evicted.empty()) return;

    auto removed = makeArray();
    for (const auto& key : evicted) {
        // The key is the scheme and the path of the URI, separated by a colon.
        const size_t colon = key.find(':');
        if (colon == std::string::npos) continue;
        auto uri = makeObject();
        setProp(uri, "scheme", makeString(key.substr(0, colon)));
        setProp(uri, "path", makeString(key.substr(colon + 1)));
        removed->arrayElements.push_back(uri);
    }
    if (removed->arrayElements.empty()) return;

    auto delta = makeObject();
    setProp(delta, "removedDocuments", removed);

    auto args = makeArray();
    args->arrayElements.push_back(delta);

    // The host is told, and the answer does not matter: a document that the
    // host has already dropped is not an error.
    sendRequest(proxy::Ext::ExtHostDocumentsAndEditors, "$acceptDocumentsAndEditorsDelta", args,
        nullptr,
        [](const std::string& message, const std::string&) {
            std::cerr << "[VSCodeProtocol] the host did not accept the removal: "
                      << message << std::endl;
        });
}

// -----------------------------------------------------------------------------
// The extensions
// -----------------------------------------------------------------------------

void VSCodeProtocol::publishExtensionList() {
    const auto list = vrutti::core::extensions::ExtensionService::listAll();
    emitToUi("extensions/installed", vrutti::core::extensions::ExtensionService::userInterfaceJson(list));
}

// The extension that gives a view.
//
// The manifest of the extension says which views it gives: the views are
// in the container of the activity bar, and each of them has the name of
// the view.
std::string VSCodeProtocol::extensionThatGivesView(const std::string& viewType) const {
    if (viewType.empty()) return "";

    for (const auto& extension : vrutti::core::extensions::ExtensionService::listAll()) {
        if (!extension.enabled) continue;
        if (!extension.contributes || extension.contributes->type != JsonNode::Type::Object) {
            continue;
        }

        auto views = extension.contributes->get("views");
        if (!views || views->type != JsonNode::Type::Object) continue;

        for (const auto& container : views->objectProperties) {
            const auto& entries = container.second;
            if (!entries || entries->type != JsonNode::Type::Array) continue;
            for (const auto& view : entries->arrayElements) {
                if (!view || view->type != JsonNode::Type::Object) continue;
                auto id = view->get("id");
                if (!id || id->type != JsonNode::Type::String) continue;
                if (std::string(id->stringValue.data(), id->stringValue.length()) != viewType) {
                    continue;
                }
                return extension.identifier;
            }
        }
    }

    return "";
}

// Wakes an extension up.
//
// The event is the one the editor uses for a view: "onView:<the name of
// the view>". The host answers when the extension is awake.
void VSCodeProtocol::activateExtension(const std::string& event,
                                       std::function<void(bool)> onDone) {
    if (event.empty()) {
        if (onDone) onDone(false);
        return;
    }

    m_requestedActivationEvents.insert(event);

    auto args = makeArray();
    args->arrayElements.push_back(makeString(event));
    args->arrayElements.push_back(makeNumber(0)); // ActivationKind.Normal

    sendRequest(proxy::Ext::ExtHostExtensionService, "$activateByEvent", args,
        [onDone](const std::shared_ptr<JsonNode>&) {
            if (onDone) onDone(true);
        },
        [onDone](const std::string& err, const std::string&) {
            std::cerr << "[VSCodeProtocol] the extension did not wake up for '"
                      << err << "'\n";
            if (onDone) onDone(false);
        });
}

void VSCodeProtocol::sendExtensionDelta(
        const std::vector<vrutti::core::extensions::ExtensionDescription>& added,
        const std::vector<vrutti::core::extensions::ExtensionDescription>& removed) {
    if (added.empty() && removed.empty()) return;

    // The shape of the upstream `IExtensionDescriptionDelta`.
    auto delta = makeObject();
    setProp(delta, "versionId", makeNumber(static_cast<double>(++m_extensionVersionId)));

    auto toRemove = makeArray();
    auto myToRemove = makeArray();
    for (const auto& description : removed) {
        auto identifier = makeObject();
        setProp(identifier, "value", makeString(description.identifier));
        setProp(identifier, "_lower", makeString(description.lowerIdentifier));
        toRemove->arrayElements.push_back(identifier);
        if (!description.isBuiltin) {
            myToRemove->arrayElements.push_back(identifier);
        }
    }
    setProp(delta, "toRemove", toRemove);

    auto toAdd = makeArray();
    auto myToAdd = makeArray();
    auto activationEvents = makeObject();
    const auto descriptions =
        vrutti::core::extensions::ExtensionService::descriptionsJson(added);
    if (descriptions) {
        for (const auto& description : descriptions->arrayElements) {
            toAdd->arrayElements.push_back(description);
        }
    }
    for (const auto& description : added) {
        if (!description.isBuiltin) {
            auto identifier = makeObject();
            setProp(identifier, "value", makeString(description.identifier));
            setProp(identifier, "_lower", makeString(description.lowerIdentifier));
            myToAdd->arrayElements.push_back(identifier);
        }

        auto events = makeArray();
        for (const auto& event : description.activationEvents) {
            events->arrayElements.push_back(makeString(event));
        }
        setProp(activationEvents, description.identifier, events);
    }
    setProp(delta, "toAdd", toAdd);
    setProp(delta, "addActivationEvents", activationEvents);
    setProp(delta, "myToRemove", myToRemove);
    setProp(delta, "myToAdd", myToAdd);

    auto args = makeArray();
    args->arrayElements.push_back(delta);

    sendRequest(proxy::Ext::ExtHostExtensionService, "$deltaExtensions", args,
        [this, added](const std::shared_ptr<JsonNode>&) {
            std::cout << "[VSCodeProtocol] the host knows about the new extensions\n";
            // The host only knows about the extension once the delta has
            // been taken. The extension is woken up after that, never
            // before.
            this->activateAddedExtensions(added);
        },
        [](const std::string& message, const std::string&) {
            std::cerr << "[VSCodeProtocol] the host did not take the extensions: "
                      << message << std::endl;
        });
}

void VSCodeProtocol::activateAddedExtensions(
        const std::vector<vrutti::core::extensions::ExtensionDescription>& added) {
    for (const auto& description : added) {
        if (description.isBuiltin) continue;

        // The reason of the activation, the way the upstream workbench
        // decides it: an event that already happened, the star, or the end
        // of the start-up.
        std::string reason;
        for (const auto& event : description.activationEvents) {
            if (m_requestedActivationEvents.count(event) > 0) {
                reason = event;
                break;
            }
            if (event == "*") {
                reason = event;
                break;
            }
            if (event == "onStartupFinished") {
                reason = event;
                break;
            }
        }

        // An extension without an event is never woken up by itself: it
        // waits for something that happens in the editor.
        if (reason.empty()) continue;

        auto identifier = makeObject();
        setProp(identifier, "value", makeString(description.identifier));
        setProp(identifier, "_lower", makeString(description.lowerIdentifier));

        // The shape of the upstream `ExtensionActivationReason`.
        auto activationReason = makeObject();
        setProp(activationReason, "startup", makeBool(false));
        setProp(activationReason, "extensionId", identifier);
        setProp(activationReason, "activationEvent", makeString(reason));

        auto args = makeArray();
        args->arrayElements.push_back(identifier);
        args->arrayElements.push_back(activationReason);

        const std::string name = description.identifier;
        sendRequest(proxy::Ext::ExtHostExtensionService, "$activate", args,
            [name](const std::shared_ptr<JsonNode>&) {
                std::cout << "[VSCodeProtocol] the extension " << name
                          << " was woken up\n";
            },
            [name](const std::string& message, const std::string&) {
                std::cerr << "[VSCodeProtocol] the extension " << name
                          << " was not woken up: " << message << std::endl;
            });
    }
}

void VSCodeProtocol::installExtension(const std::string& location, bool isAddress) {
    std::string path = location;
    std::string downloaded;

    if (isAddress) {
        // The file is fetched first, and it is removed when the installation
        // is done -- whatever the outcome.
        std::string error;
        if (!vrutti::core::utils::HttpDownload::download(
                location, "", downloaded, 256ull * 1024 * 1024, error)) {
            auto failure = makeObject();
            setProp(failure, "message", makeString("the extension could not be fetched: " + error));
            emitToUi("extensions/error", failure);
            return;
        }
        path = downloaded;
    }

    vrutti::core::extensions::ExtensionDescription installed;
    std::string error;
    std::string errorCode;
    const bool ok = vrutti::core::extensions::ExtensionService::installVsix(
        path, installed, error, errorCode);

    if (!downloaded.empty()) {
        std::error_code ec;
        std::filesystem::remove(downloaded, ec);
    }

    if (!ok) {
        auto failure = makeObject();
        setProp(failure, "message", makeString(error));
        setProp(failure, "code", makeString(errorCode));
        emitToUi("extensions/error", failure);
        return;
    }

    // The host has to learn about the new extension, otherwise it would only
    // be there after a restart.
    std::vector<vrutti::core::extensions::ExtensionDescription> added;
    added.push_back(installed);
    std::vector<vrutti::core::extensions::ExtensionDescription> removed;
    sendExtensionDelta(added, removed);

    publishExtensionList();

    auto event = makeObject();
    setProp(event, "id", makeString(installed.identifier));
    setProp(event, "version", makeString(installed.version));
    emitToUi("extensions/installed_one", event);

    std::cout << "[VSCodeProtocol] the extension " << installed.identifier
              << " was installed\n";
}

void VSCodeProtocol::removeExtension(const std::string& identifier) {
    // The extension has to be known before it goes, so that the host can be
    // told what it has to forget.
    vrutti::core::extensions::ExtensionDescription removed;
    bool found = false;
    for (const auto& description : vrutti::core::extensions::ExtensionService::listAll()) {
        if (description.identifier == identifier ||
            description.lowerIdentifier == toLowerIdentifier(identifier) ||
            description.name == identifier) {
            removed = description;
            found = true;
            break;
        }
    }

    // The themes of the extension are asked for before it goes away: once
    // its folder is gone, the editor can no longer tell which theme came
    // from it.
    auto colorThemes = themeList(false);
    auto iconThemes = themeList(true);

    std::string error;
    std::string errorCode;
    if (!vrutti::core::extensions::ExtensionService::uninstall(identifier, error, errorCode)) {
        auto failure = makeObject();
        setProp(failure, "message", makeString(error));
        setProp(failure, "code", makeString(errorCode));
        emitToUi("extensions/error", failure);
        return;
    }

    if (found) {
        std::vector<vrutti::core::extensions::ExtensionDescription> added;
        std::vector<vrutti::core::extensions::ExtensionDescription> gone;
        gone.push_back(removed);
        sendExtensionDelta(added, gone);

        // The page has to forget what the extension gave to it: the icon of
        // the activity bar, the views of the sidebar and everything else.
        // Without this the icon of the extension stays in the bar and opens
        // an empty pane.
        auto goneEvent = makeObject();
        setProp(goneEvent, "id", makeString(removed.identifier));
        emitToUi("extensions/removed", goneEvent);

        // A theme of an extension that is not there any more cannot be
        // shown: the editor goes back to the built-in colours and to the
        // built-in icons.
        forgetThemesOf(removed.name, colorThemes, iconThemes);
    }

    publishExtensionList();
    emitThemeList("themes/available", false);
    emitThemeList("icon_themes/available", true);
    std::cout << "[VSCodeProtocol] the extension " << identifier << " was removed\n";
}

void VSCodeProtocol::toggleExtension(const std::string& identifier, bool enabled) {
    std::string error;
    std::string errorCode;
    if (!vrutti::core::extensions::ExtensionService::setEnabled(
            identifier, enabled, error, errorCode)) {
        auto failure = makeObject();
        setProp(failure, "message", makeString(error));
        setProp(failure, "code", makeString(errorCode));
        emitToUi("extensions/error", failure);
        return;
    }

    // A turned off extension leaves the host, a turned on one comes back.
    vrutti::core::extensions::ExtensionDescription description;
    bool found = false;
    for (const auto& candidate : vrutti::core::extensions::ExtensionService::listAll()) {
        if (candidate.identifier == identifier ||
            candidate.lowerIdentifier == toLowerIdentifier(identifier) ||
            candidate.name == identifier) {
            description = candidate;
            found = true;
            break;
        }
    }

    // The themes of the extension are asked for before it is turned off: a
    // theme of a turned off extension is not on offer any more.
    auto colorThemes = themeList(false);
    auto iconThemes = themeList(true);

    if (found) {
        std::vector<vrutti::core::extensions::ExtensionDescription> added;
        std::vector<vrutti::core::extensions::ExtensionDescription> removed;
        if (enabled) {
            added.push_back(description);
        } else {
            removed.push_back(description);

            // The page has to forget what the extension gave to it.
            auto goneEvent = makeObject();
            setProp(goneEvent, "id", makeString(description.identifier));
            emitToUi("extensions/removed", goneEvent);
        }
        sendExtensionDelta(added, removed);
    }

    if (found && !enabled) {
        // A theme of an extension that is turned off cannot be shown: the
        // editor goes back to the built-in colours and to the built-in
        // icons.
        forgetThemesOf(description.name, colorThemes, iconThemes);
    }

    publishExtensionList();
    emitThemeList("themes/available", false);
    emitThemeList("icon_themes/available", true);
}

} // namespace vrutti::core::ipc
