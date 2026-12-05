#include "lifetime/mapping.hpp"
#include "lifetime/token.hpp"

#include <cassert>
#include <cstdio>
#include <vector>

static int failures = 0;
static int unmap_calls = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int main() {
    unmap_calls = 0;
    {
        std::vector<std::uint8_t> storage(64, 0xAB);
        lifetime::Token tok(99);
        lifetime::Mapping m(
            std::move(tok),
            storage.data(),
            storage.size(),
            [](void*, std::size_t) { ++unmap_calls; });

        CHECK(m.valid());
        CHECK(m.size() == 64);
        CHECK(static_cast<std::uint8_t*>(m.cpu())[0] == 0xAB);
    }
    // destructor must have forced unmap exactly once
    CHECK(unmap_calls == 1);

    unmap_calls = 0;
    {
        std::vector<std::uint8_t> storage(16);
        lifetime::Mapping m(
            lifetime::Token(1),
            storage.data(),
            storage.size(),
            [](void*, std::size_t) { ++unmap_calls; });
        m.force_unmap();
        CHECK(!m.valid());
        CHECK(unmap_calls == 1);
        // second force_unmap must be a no-op
        m.force_unmap();
        CHECK(unmap_calls == 1);
    }
    CHECK(unmap_calls == 1);

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("test_mapping OK\n");
    return 0;
}