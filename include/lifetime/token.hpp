#pragma once

#include <cstdint>
#include <utility>

namespace lifetime {

/// Opaque, move-only ownership token.
/// Crossing a module / FFI boundary carries this instead of a raw pointer.
/// The receiver may mint a Handle only while the Token is alive.
class Token {
public:
    Token() noexcept = default;
    explicit Token(std::uint64_t id) noexcept : id_(id) {}

    Token(const Token&) = delete;
    Token& operator=(const Token&) = delete;

    Token(Token&& other) noexcept : id_(other.id_) { other.id_ = 0; }
    Token& operator=(Token&& other) noexcept {
        if (this != &other) {
            id_ = other.id_;
            other.id_ = 0;
        }
        return *this;
    }

    [[nodiscard]] bool valid() const noexcept { return id_ != 0; }
    [[nodiscard]] std::uint64_t id() const noexcept { return id_; }

    /// Explicitly release ownership. After this the Token is empty.
    void release() noexcept { id_ = 0; }

private:
    std::uint64_t id_ = 0;
};

}  // namespace lifetime