#include "lifetime/buffer.hpp"

#include <cstdio>
#include <thread>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int main() {
    // Basic ownership
    {
        lifetime::Buffer buf(128);
        CHECK(buf.valid());
        CHECK(buf.size() == 128);

        auto mapping = buf.map();
        CHECK(mapping.valid());
        CHECK(mapping.size() == 128);
        // mapping destructor forces unmap before we destroy the buffer
    }

    // Drain before destroy: outstanding RefGuard must be released
    {
        lifetime::Buffer buf(64);
        auto* drain = &buf.drain();
        std::thread worker([drain] {
            lifetime::RefGuard g(*drain);
            // simulated work
        });
        // destroy will wait_zero()
        buf.destroy();
        worker.join();
        CHECK(!buf.valid());
    }

    // Move leaves source empty
    {
        lifetime::Buffer a(32);
        lifetime::Buffer b = std::move(a);
        CHECK(!a.valid());
        CHECK(b.valid());
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("test_buffer_lifetime OK\n");
    return 0;
}