#pragma once

#include "lifetime/token.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>

namespace lifetime {

/// RAII CPU mapping of a buffer (DMA-style).
/// Destructor forces unmap. The CPU pointer must not be used after the Mapping is destroyed.
class Mapping {
public:
    using UnmapFn = std::function<void(void* cpu, std::size_t size)>;

    Mapping() noexcept = default;

    /// SAFETY: `cpu` is valid only while this Mapping object lives.
    ///         `unmap` is called exactly once in the destructor (or in force_unmap()).
    Mapping(Token token, void* cpu, std::size_t size, UnmapFn unmap)
        : token_(std::move(token)), cpu_(cpu), size_(size), unmap_(std::move(unmap)) {}

    Mapping(const Mapping&) = delete;
    Mapping& operator=(const Mapping&) = delete;

    Mapping(Mapping&& other) noexcept
        : token_(std::move(other.token_)),
          cpu_(other.cpu_),
          size_(other.size_),
          unmap_(std::move(other.unmap_)) {
        other.cpu_ = nullptr;
        other.size_ = 0;
    }

    Mapping& operator=(Mapping&& other) noexcept {
        if (this != &other) {
            force_unmap();
            token_ = std::move(other.token_);
            cpu_ = other.cpu_;
            size_ = other.size_;
            unmap_ = std::move(other.unmap_);
            other.cpu_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~Mapping() { force_unmap(); }

    [[nodiscard]] bool valid() const noexcept { return cpu_ != nullptr && token_.valid(); }
    [[nodiscard]] void* cpu() const noexcept { return cpu_; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] const Token& token() const noexcept { return token_; }

    /// Explicit early unmap. After this, cpu() returns nullptr.
    void force_unmap() noexcept {
        if (cpu_ && unmap_) {
            unmap_(cpu_, size_);
        }
        cpu_ = nullptr;
        size_ = 0;
        unmap_ = nullptr;
        token_.release();
    }

private:
    Token token_;
    void* cpu_ = nullptr;
    std::size_t size_ = 0;
    UnmapFn unmap_;
};

}  // namespace lifetime