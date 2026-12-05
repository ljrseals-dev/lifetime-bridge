#pragma once

#include <atomic>
#include <cstdint>

namespace lifetime {

/// Counts outstanding references / work items.
/// Destroy paths must call wait_zero() before freeing the underlying object.
/// Models “drain workqueues / interrupt handlers before free”.
/// Move transfers the current count; the source is left at zero.
class RefDrain {
public:
    RefDrain() noexcept = default;

    RefDrain(const RefDrain&) = delete;
    RefDrain& operator=(const RefDrain&) = delete;

    RefDrain(RefDrain&& other) noexcept
        : count_(other.count_.exchange(0, std::memory_order_acq_rel)) {}

    RefDrain& operator=(RefDrain&& other) noexcept {
        if (this != &other) {
            count_.store(other.count_.exchange(0, std::memory_order_acq_rel),
                         std::memory_order_release);
        }
        return *this;
    }

    void add_ref() noexcept { count_.fetch_add(1, std::memory_order_acq_rel); }
    void release() noexcept {
        const auto prev = count_.fetch_sub(1, std::memory_order_acq_rel);
        // prev == 1 means we just hit zero; nothing else required for the scaffold.
        (void)prev;
    }

    [[nodiscard]] std::uint32_t count() const noexcept {
        return count_.load(std::memory_order_acquire);
    }

    /// Spin-wait until no outstanding references remain.
    /// In a real engine this would be a condition variable or job-system fence.
    void wait_zero() const noexcept {
        while (count_.load(std::memory_order_acquire) != 0) {
            // busy-wait is acceptable for the research scaffold
        }
    }

private:
    std::atomic<std::uint32_t> count_{0};
};

/// RAII helper that increments on construction and decrements on destruction.
class RefGuard {
public:
    explicit RefGuard(RefDrain& d) noexcept : drain_(&d) { drain_->add_ref(); }
    ~RefGuard() {
        if (drain_) drain_->release();
    }

    RefGuard(const RefGuard&) = delete;
    RefGuard& operator=(const RefGuard&) = delete;

    RefGuard(RefGuard&& other) noexcept : drain_(other.drain_) { other.drain_ = nullptr; }
    RefGuard& operator=(RefGuard&& other) noexcept {
        if (this != &other) {
            if (drain_) drain_->release();
            drain_ = other.drain_;
            other.drain_ = nullptr;
        }
        return *this;
    }

private:
    RefDrain* drain_ = nullptr;
};

}  // namespace lifetime