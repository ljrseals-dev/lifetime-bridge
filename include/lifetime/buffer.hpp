#pragma once

#include "lifetime/mapping.hpp"
#include "lifetime/ref_drain.hpp"
#include "lifetime/token.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace lifetime {

/// Simple owned buffer that demonstrates the full ownership chain:
/// Token → optional Mapping → forced unmap before free → RefDrain before destroy.
class Buffer {
public:
    static std::uint64_t next_id() {
        static std::uint64_t n = 1;
        return n++;
    }

    Buffer() = default;

    explicit Buffer(std::size_t size)
        : token_(next_id()), data_(size), size_(size) {}

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;

    Buffer(Buffer&& other) noexcept
        : token_(std::move(other.token_)),
          data_(std::move(other.data_)),
          size_(other.size_),
          drain_(std::move(other.drain_)) {
        other.size_ = 0;
    }

    Buffer& operator=(Buffer&& other) noexcept {
        if (this != &other) {
            destroy();
            token_ = std::move(other.token_);
            data_ = std::move(other.data_);
            size_ = other.size_;
            drain_ = std::move(other.drain_);
            other.size_ = 0;
        }
        return *this;
    }

    ~Buffer() { destroy(); }

    [[nodiscard]] bool valid() const noexcept { return token_.valid() && size_ > 0; }
    [[nodiscard]] const Token& token() const noexcept { return token_; }
    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] RefDrain& drain() noexcept { return drain_; }

    /// Map for CPU access. The returned Mapping forces unmap on destruction.
    /// SAFETY: Do not keep the CPU pointer after the Mapping is destroyed.
    [[nodiscard]] Mapping map() {
        if (!valid()) return Mapping{};
        // In a real DMA path this would call into a backend.
        // Here we just expose the vector data and record an unmap no-op that clears state.
        auto* cpu = data_.data();
        const auto sz = size_;
        return Mapping(Token(token_.id()), cpu, sz, [](void*, std::size_t) {
            // unmap side-effect would live here; for the scaffold it is a no-op
        });
    }

    /// Destroy path: drain references, then release storage.
    void destroy() {
        if (!token_.valid()) return;
        drain_.wait_zero();
        data_.clear();
        data_.shrink_to_fit();
        size_ = 0;
        token_.release();
    }

private:
    Token token_;
    std::vector<std::uint8_t> data_;
    std::size_t size_ = 0;
    RefDrain drain_;
};

}  // namespace lifetime