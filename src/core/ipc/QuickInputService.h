#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "core/utils/Json.h"

namespace vrutti::core::ipc {

using vrutti::core::utils::JsonNode;

// -----------------------------------------------------------------------------
// QuickInputService -- the pickers of the extensions.
//
// The extension host asks the core to show something to the user and waits for
// the answer: a quick pick with a list of things to choose from, or a box in
// which something is written. These are the two calls that every extension
// uses sooner or later:
//
//     vscode.window.showQuickPick(items)   -> MainThreadQuickOpen.$show
//     vscode.window.showInputBox(options)  -> MainThreadQuickOpen.$input
//
// The core cannot show them itself -- the page of the editor is what the user
// sees -- so the core asks the page and waits for the answer of the page.
//
// The two sides speak in two numbers:
//
//   * the instance is the number the host gave to the picker. The host uses
//     it in the calls that follow, so the core keeps it.
//
//   * the session is the number the core gave to the page. The page uses it
//     when it answers, and the core uses it to find the picker that waits.
//
// The two counters of the host are apart: the picker of `showQuickPick` and
// the picker of `createQuickPick` have counters of their own, and the same
// number can be in both of them. The core keeps the two kinds apart as well.
// -----------------------------------------------------------------------------
class QuickInputService {
public:
    // How the service tells the page something.
    using PageCall = std::function<void(const std::string& method,
                                         const std::shared_ptr<JsonNode>& params)>;

    // What the user chose in a quick pick.
    struct Pick {
        // The picker was closed without a choice.
        bool cancelled = true;
        // The number of the thing that was chosen.
        int index = -1;
        // The numbers of the things that were chosen, when more than one
        // thing may be chosen at the same time.
        std::vector<int> indexes;
    };

    // What the user wrote in a box.
    struct Input {
        // The box was closed without anything in it.
        bool cancelled = true;
        // The text of the user.
        std::string text;
    };

    // How the picker looks.
    struct Options {
        std::string title;
        std::string placeHolder;
        std::string prompt;
        // The text that is in the box when it comes.
        std::string value;
        // More than one thing may be chosen at the same time.
        bool canPickMany = false;
        // The description of a thing is part of the text that is looked for.
        bool matchOnDescription = true;
        // The detail of a thing is part of the text that is looked for.
        bool matchOnDetail = true;
        // What is written in the box is hidden.
        bool password = false;
    };

    // How long a picker may wait for the user.
    //
    // The page answers when the user chooses. A page that never answers -- a
    // message that was lost, a page that was closed -- would leave the
    // extension waiting for ever, and an extension that waits cannot be
    // stopped. The picker is therefore given up on after this time, and the
    // answer is "nothing was chosen".
    static constexpr std::chrono::milliseconds kDefaultTimeout{5 * 60 * 1000};

    explicit QuickInputService(PageCall toPage,
                               std::chrono::milliseconds timeout = kDefaultTimeout);
    ~QuickInputService();

    QuickInputService(const QuickInputService&) = delete;
    QuickInputService& operator=(const QuickInputService&) = delete;

    // Shows the quick pick of the instance and waits for the user.
    //
    // The answer comes when the user chooses something, or when the picker is
    // given up on.
    void showQuickPick(int instance,
                       const Options& options,
                       std::function<void(const Pick&)> onAnswer);

    // The list of the things of the quick pick of the instance.
    //
    // The things come after the picker is shown: the host sends the picker
    // first and the list when the extension has the list.
    void setItems(int instance, const std::shared_ptr<JsonNode>& items);

    // The error of the quick pick of the instance.
    //
    // The error is shown in the place of the list of the things.
    void setError(int instance, const std::string& message);

    // Shows the box in which something is written and waits for the user.
    void showInput(const Options& options,
                   std::function<void(const Input&)> onAnswer);

    // The page answered.
    //
    // The answer of a quick pick is `{ "id": N, "picked": 2 }` or
    // `{ "id": N, "picked": [2, 5] }`; the answer of a box is
    // `{ "id": N, "text": "..." }`. An answer of `{ "id": N, "cancelled":
    // true }` says that the user chose nothing.
    void answer(int session, const std::shared_ptr<JsonNode>& answer);

    // How many pickers wait for the user.
    size_t waiting() const;

private:
    // A picker that waits for the user.
    struct Waiter {
        enum class Kind { Pick, Input };

        Kind kind = Kind::Pick;
        // The number the page knows the picker by.
        int session = 0;
        // The number the host knows the picker by. A box has none: the host
        // does not name it.
        int instance = -1;
        // When the picker is given up on.
        std::chrono::steady_clock::time_point deadline;
        // The answer of a quick pick.
        std::function<void(const Pick&)> onPick;
        // The answer of a box.
        std::function<void(const Input&)> onInput;
    };

    // The thread that gives up on the pickers that nobody answered.
    void reap();

    // The answer of a picker that ran out of time.
    void cancel(const std::shared_ptr<Waiter>& waiter);

    // How the page is told about a picker.
    PageCall m_toPage;

    // How long a picker waits.
    std::chrono::milliseconds m_timeout;

    mutable std::mutex m_mutex;
    std::condition_variable m_signal;

    // The pickers that wait for the user, by the number the page knows them
    // by.
    std::unordered_map<int, std::shared_ptr<Waiter>> m_waiting;

    // The quick picks that wait for the user, by the number the host knows
    // them by.
    std::unordered_map<int, int> m_picks;

    // The number of the next picker. It is never zero: zero is the number of
    // "there is no picker".
    int m_nextSession = 1;

    // The thread that gives up on the pickers. It ends when the service does.
    std::atomic<bool> m_running{true};
    std::thread m_reaper;
};

} // namespace vrutti::core::ipc
