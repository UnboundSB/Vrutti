#include "QuickInputService.h"

#include <algorithm>

namespace vrutti::core::ipc {

namespace {

    // --- the JSON of the events ------------------------------------------------

    std::shared_ptr<JsonNode> makeObject() {
        return std::make_shared<JsonNode>(JsonNode::Type::Object);
    }

    std::shared_ptr<JsonNode> makeArray() {
        return std::make_shared<JsonNode>(JsonNode::Type::Array);
    }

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

    void setProp(const std::shared_ptr<JsonNode>& obj, const std::string& key,
                 const std::shared_ptr<JsonNode>& value) {
        if (!obj || obj->type != JsonNode::Type::Object) return;
        obj->objectProperties.emplace_back(key, value);
    }

    // The text of a field of an object. A field that is not there is empty.
    std::string textField(const std::shared_ptr<JsonNode>& node, const char* name) {
        if (!node || node->type != JsonNode::Type::Object) return "";
        auto field = node->get(name);
        if (!field || field->type != JsonNode::Type::String) return "";
        return std::string(field->stringValue.data(), field->stringValue.length());
    }

    // The value of a flag of an object. A flag that is not there keeps the
    // value it had.
    bool boolField(const std::shared_ptr<JsonNode>& node, const char* name,
                   bool fallback) {
        if (!node || node->type != JsonNode::Type::Object) return fallback;
        auto field = node->get(name);
        if (!field || field->type != JsonNode::Type::Boolean) return fallback;
        return field->boolValue;
    }

} // namespace

// -----------------------------------------------------------------------------
// The life of the service
// -----------------------------------------------------------------------------

QuickInputService::QuickInputService(PageCall toPage,
                                     std::chrono::milliseconds timeout)
    : m_toPage(std::move(toPage)), m_timeout(timeout) {
    m_reaper = std::thread([this] { reap(); });
}

QuickInputService::~QuickInputService() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_running = false;
    }
    // The thread of the pickers that ran out of time is waiting for the
    // moment it has to look. It is woken up, and it ends.
    m_signal.notify_all();
    if (m_reaper.joinable()) {
        m_reaper.join();
    }
}

// -----------------------------------------------------------------------------
// The quick pick
// -----------------------------------------------------------------------------

void QuickInputService::showQuickPick(int instance, const Options& options,
                                      std::function<void(const Pick&)> onAnswer) {
    auto waiter = std::make_shared<Waiter>();
    waiter->kind = Waiter::Kind::Pick;
    waiter->instance = instance;
    waiter->onPick = std::move(onAnswer);

    int session = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_running) return;
        session = m_nextSession++;
        waiter->session = session;
        waiter->deadline = std::chrono::steady_clock::now() + m_timeout;
        m_waiting[session] = waiter;
        m_picks[instance] = session;
    }
    m_signal.notify_all();

    // The page is told about the picker. The list of the things comes later:
    // the host sends the picker first and the list when the extension has
    // the list.
    auto params = makeObject();
    setProp(params, "id", makeNumber(session));
    setProp(params, "kind", makeString("pick"));
    setProp(params, "title", makeString(options.title));
    setProp(params, "placeHolder", makeString(options.placeHolder));
    setProp(params, "prompt", makeString(options.prompt));
    setProp(params, "canPickMany", makeBool(options.canPickMany));
    setProp(params, "matchOnDescription", makeBool(options.matchOnDescription));
    setProp(params, "matchOnDetail", makeBool(options.matchOnDetail));
    m_toPage("quickinput/show", params);
}

void QuickInputService::setItems(int instance, const std::shared_ptr<JsonNode>& items) {
    int session = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto found = m_picks.find(instance);
        if (found == m_picks.end()) return;   // the picker is gone
        session = found->second;
    }

    auto params = makeObject();
    setProp(params, "id", makeNumber(session));
    setProp(params, "items", items ? items : makeArray());
    m_toPage("quickinput/items", params);
}

void QuickInputService::setError(int instance, const std::string& message) {
    int session = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto found = m_picks.find(instance);
        if (found == m_picks.end()) return;   // the picker is gone
        session = found->second;
    }

    auto params = makeObject();
    setProp(params, "id", makeNumber(session));
    setProp(params, "message", makeString(message));
    m_toPage("quickinput/error", params);
}

// -----------------------------------------------------------------------------
// The box in which something is written
// -----------------------------------------------------------------------------

void QuickInputService::showInput(const Options& options,
                                  std::function<void(const Input&)> onAnswer) {
    auto waiter = std::make_shared<Waiter>();
    waiter->kind = Waiter::Kind::Input;
    waiter->instance = -1;
    waiter->onInput = std::move(onAnswer);

    int session = 0;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_running) return;
        session = m_nextSession++;
        waiter->session = session;
        waiter->deadline = std::chrono::steady_clock::now() + m_timeout;
        m_waiting[session] = waiter;
    }
    m_signal.notify_all();

    auto params = makeObject();
    setProp(params, "id", makeNumber(session));
    setProp(params, "kind", makeString("input"));
    setProp(params, "title", makeString(options.title));
    setProp(params, "placeHolder", makeString(options.placeHolder));
    setProp(params, "prompt", makeString(options.prompt));
    setProp(params, "value", makeString(options.value));
    setProp(params, "password", makeBool(options.password));
    m_toPage("quickinput/show", params);
}

// -----------------------------------------------------------------------------
// The answer of the page
// -----------------------------------------------------------------------------

void QuickInputService::answer(int session, const std::shared_ptr<JsonNode>& answer) {
    std::shared_ptr<Waiter> waiter;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto found = m_waiting.find(session);
        if (found == m_waiting.end()) return;   // nobody waits for this answer
        waiter = found->second;
        m_waiting.erase(found);
        if (waiter->kind == Waiter::Kind::Pick && waiter->instance >= 0) {
            m_picks.erase(waiter->instance);
        }
    }
    m_signal.notify_all();

    if (waiter->kind == Waiter::Kind::Pick) {
        Pick pick;
        if (answer && answer->type == JsonNode::Type::Object) {
            auto picked = answer->get("picked");
            if (picked && picked->type == JsonNode::Type::Number) {
                pick.cancelled = false;
                pick.index = static_cast<int>(picked->numberValue);
            } else if (picked && picked->type == JsonNode::Type::Array) {
                pick.cancelled = false;
                for (const auto& item : picked->arrayElements) {
                    if (!item || item->type != JsonNode::Type::Number) continue;
                    pick.indexes.push_back(static_cast<int>(item->numberValue));
                }
                if (!pick.indexes.empty()) {
                    pick.index = pick.indexes.front();
                }
            }
        }
        if (waiter->onPick) waiter->onPick(pick);
        return;
    }

    Input input;
    if (answer && answer->type == JsonNode::Type::Object) {
        auto text = answer->get("text");
        if (text && text->type == JsonNode::Type::String) {
            input.cancelled = false;
            input.text = std::string(text->stringValue.data(), text->stringValue.length());
        }
    }
    if (waiter->onInput) waiter->onInput(input);
}

size_t QuickInputService::waiting() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_waiting.size();
}

// -----------------------------------------------------------------------------
// The pickers that nobody answered
// -----------------------------------------------------------------------------

void QuickInputService::cancel(const std::shared_ptr<Waiter>& waiter) {
    if (waiter->kind == Waiter::Kind::Pick) {
        Pick pick;   // nothing was chosen
        if (waiter->onPick) waiter->onPick(pick);
        return;
    }
    Input input;   // nothing was written
    if (waiter->onInput) waiter->onInput(input);
}

void QuickInputService::reap() {
    std::unique_lock<std::mutex> lock(m_mutex);
    while (m_running) {
        if (m_waiting.empty()) {
            m_signal.wait(lock, [this] { return !m_running || !m_waiting.empty(); });
            continue;
        }

        // The soonest moment at which a picker runs out of time.
        auto soonest = m_waiting.begin()->second->deadline;
        for (const auto& entry : m_waiting) {
            if (entry.second->deadline < soonest) soonest = entry.second->deadline;
        }

        m_signal.wait_until(lock, soonest, [this] { return !m_running; });
        if (!m_running) break;

        const auto now = std::chrono::steady_clock::now();
        std::vector<std::shared_ptr<Waiter>> expired;
        for (auto it = m_waiting.begin(); it != m_waiting.end();) {
            if (now >= it->second->deadline) {
                expired.push_back(it->second);
                if (it->second->kind == Waiter::Kind::Pick &&
                    it->second->instance >= 0) {
                    m_picks.erase(it->second->instance);
                }
                it = m_waiting.erase(it);
            } else {
                ++it;
            }
        }

        // The answer is given outside of the lock: the answer may start
        // another picker, and that picker wants the lock.
        lock.unlock();
        for (const auto& waiter : expired) {
            cancel(waiter);
        }
        lock.lock();
    }
}

} // namespace vrutti::core::ipc
