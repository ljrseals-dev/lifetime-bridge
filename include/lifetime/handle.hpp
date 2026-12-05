#pragma once

#include "lifetime/token.hpp"

#include <cstdint>

namespace lifetime {

/// Non-owning typed view of a resource.
/// SAFETY: A Handle is only valid while the corresponding Token is alive.
///          The caller must not use the Handle after the Token is moved or released.
template <typename T>
class Handle {
public:
    Handle() noexcept = default;

    /// SAFETY: `token` must remain valid for the entire lifetime of this Handle
    ///         (or until reset()). The pointee must outlive the Token.
    Handle(Token& token, T* ptr) noexcept
        : token_id_(token.id()), ptr_(ptr) {}

    [[nodiscard]] bool valid() const noexcept { return token_id_ != 0 && ptr_ != nullptr; }
    [[nodiscard]] std::uint64_t token_id() const noexcept { return token_id_; }

    [[nodiscard]] T* get() const noexcept { return ptr_; }
    [[nodiscard]] T& operator*() const noexcept { return *ptr_; }
    [[nodiscard]] T* operator->() const noexcept { return ptr_; }

    void reset() noexcept {
        token_id_ = 0;
        ptr_ = nullptr;
    }

private:
    std::uint64_t token_id_ = 0;
    T* ptr_ = nullptr;
};

}  // namespace lifetime