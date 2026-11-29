// -----------------------------------------------------------------------------
// The words of the system that the tests need.
//
// The tests run on every system: the helpers here hide the names that are
// different on the other systems, so that the body of a test reads the same
// everywhere -- and so that the tests can be run in the container of the
// editor, where there is no windows at all.
// -----------------------------------------------------------------------------
#pragma once

#include <chrono>
#include <cstdint>
#include <string>

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#include <unistd.h>
#endif

namespace vrutti::tests {

    // The number of the process.
    //
    // The name of the pipe of the tests is made of it, so that two tests
    // that run at the same time never share the same pipe.
    inline int processId() {
#ifdef _WIN32
        return static_cast<int>(GetCurrentProcessId());
#else
        return static_cast<int>(getpid());
#endif
    }

    // The number of milliseconds that have passed since the start of the
    // clock of the process.
    //
    // It is used for the deadlines: a wait that never ends is a failure,
    // and the deadline is what says so.
    inline uint64_t tickCount() {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch())
                .count());
    }

    // Sets a variable of the environment of the process.
    //
    // An empty value takes the variable away, the way windows does it. The
    // core reads a variable that is empty as one that is not there.
    inline void setEnvironment(const std::string& name, const std::string& value) {
#ifdef _WIN32
        _putenv_s(name.c_str(), value.c_str());
#else
        if (value.empty()) {
            ::unsetenv(name.c_str());
        } else {
            ::setenv(name.c_str(), value.c_str(), 1);
        }
#endif
    }

} // namespace vrutti::tests
