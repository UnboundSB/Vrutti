// -----------------------------------------------------------------------------
// HostileRunner -- runs pieces of work that must not be trusted.
//
// A piece of work that never finishes must not take the whole test with it.
// The work therefore runs on a thread of its own and the test watches from
// the outside. When the work does not finish in time the test says so and
// goes on.
//
// The thread that is stuck cannot be stopped: a thread that is inside a loop
// that never ends only stops when the process ends. The runner therefore
// leaves it alone when it is destroyed.
//
// The counters live in the runner and not on the stack of the test, so the
// test never reads a value that belongs to a thread that is gone. That was
// the way the first version of the fuzz tests died: the flag that said "the
// work is done" was on the stack of the caller and was read after it was
// gone.
//
// The state of the runner lives in a piece that is shared with the thread, and
// not in the runner itself. The thread outlives the runner -- it is left
// alone and it ends with the process -- and it must not touch a thing that is
// gone. The first version kept the mutex, the signal and the counters in the
// runner, so the thread woke up after the runner was destroyed, locked a
// mutex that was no longer there, and the suite died with a signal that
// looked like the fault of the code under test.
// -----------------------------------------------------------------------------
#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

namespace vrutti::tests {

class HostileRunner {
public:
    HostileRunner() : m_state(std::make_shared<State>()) {
        // The thread keeps the state alive by itself: it holds a copy of the
        // pointer, so the state outlives the runner.
        std::shared_ptr<State> state = m_state;
        m_thread = std::thread([state]() { state->run(); });
    }

    ~HostileRunner() {
        {
            std::lock_guard<std::mutex> lock(m_state->mutex);
            m_state->stop = true;
        }
        m_state->signal.notify_all();
        if (m_thread.joinable()) {
            // The thread may be inside a piece of work that never finishes.
            // It cannot be joined without waiting for it, so it is left to
            // end with the process. What it works on is not the runner: the
            // state is shared and lives as long as the thread needs it.
            m_thread.detach();
        }
    }

    HostileRunner(const HostileRunner&) = delete;
    HostileRunner& operator=(const HostileRunner&) = delete;

    // Hands a piece of work to the runner.
    //
    // The work is called without an argument; everything it needs is
    // captured by the caller. The work must not outlive what it captures.
    void push(std::function<void()> work) {
        {
            std::lock_guard<std::mutex> lock(m_state->mutex);
            m_state->jobs.push_back(std::move(work));
        }
        m_state->signal.notify_one();
    }

    // Waits until every piece of work that was handed over is done.
    //
    // Returns false when the time is up. `started()` and `done()` then say
    // which piece of work is the one that hangs: the one after `done()`.
    bool waitIdle(int timeoutMs) {
        const auto deadline = std::chrono::steady_clock::now() +
                              std::chrono::milliseconds(timeoutMs);
        std::unique_lock<std::mutex> lock(m_state->mutex);
        while (!m_state->jobs.empty() || m_state->working) {
            if (m_state->signal.wait_until(lock, deadline) == std::cv_status::timeout) {
                return false;
            }
        }
        return true;
    }

    // How many pieces of work were done.
    size_t done() const { return m_state->done.load(); }

    // How many pieces of work were started. The one that hangs is the one
    // with the number `started() - 1`.
    size_t started() const { return m_state->started.load(); }

private:
    // The state of the runner and of its thread.
    //
    // It is shared and not owned by the runner alone, because the thread may
    // still be running when the runner is gone.
    struct State {
        void run() {
            for (;;) {
                std::function<void()> job;
                {
                    std::unique_lock<std::mutex> lock(mutex);
                    signal.wait(lock, [this]() { return stop || !jobs.empty(); });
                    if (jobs.empty()) {
                        if (stop) return;
                        continue;
                    }
                    job = std::move(jobs.front());
                    jobs.pop_front();
                    working = true;
                    started.fetch_add(1);
                }

                job();

                {
                    std::lock_guard<std::mutex> lock(mutex);
                    working = false;
                    done.fetch_add(1);
                }
                signal.notify_all();
            }
        }

        mutable std::mutex mutex;
        std::condition_variable signal;
        std::deque<std::function<void()>> jobs;
        bool working = false;
        std::atomic<size_t> done{0};
        std::atomic<size_t> started{0};
        bool stop = false;
    };

    std::shared_ptr<State> m_state;
    std::thread m_thread;
};

} // namespace vrutti::tests
