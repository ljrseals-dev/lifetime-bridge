#pragma once

#include <functional>
#include <utility>
#include <vector>

namespace lifetime {

/// Records cleanup actions in reverse order of registration.
/// On failure (or explicit rollback) the actions run LIFO.
/// Models “partial initialization must roll back”.
class InitGuard {
public:
    using Cleanup = std::function<void()>;

    InitGuard() = default;
    ~InitGuard() { rollback(); }

    InitGuard(const InitGuard&) = delete;
    InitGuard& operator=(const InitGuard&) = delete;

    InitGuard(InitGuard&& other) noexcept : cleanups_(std::move(other.cleanups_)) {
        other.cleanups_.clear();
    }
    InitGuard& operator=(InitGuard&& other) noexcept {
        if (this != &other) {
            rollback();
            cleanups_ = std::move(other.cleanups_);
            other.cleanups_.clear();
        }
        return *this;
    }

    void push(Cleanup c) { cleanups_.push_back(std::move(c)); }

    /// Commit: discard cleanups so destructor does nothing.
    void commit() noexcept { cleanups_.clear(); }

    /// Run all cleanups in reverse order and clear.
    void rollback() noexcept {
        while (!cleanups_.empty()) {
            auto c = std::move(cleanups_.back());
            cleanups_.pop_back();
            if (c) c();
        }
    }

private:
    std::vector<Cleanup> cleanups_;
};

}  // namespace lifetime