#include "lifetime/handle.hpp"
#include "lifetime/token.hpp"

#include <cassert>
#include <cstdio>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int main() {
    {
        lifetime::Token t(42);
        CHECK(t.valid());
        CHECK(t.id() == 42);

        int value = 7;
        lifetime::Handle<int> h(t, &value);
        CHECK(h.valid());
        CHECK(h.token_id() == 42);
        CHECK(*h == 7);

        t.release();
        // Handle still holds the old id; validity is a soft check in the scaffold.
        // Real engines would invalidate handles via generation counters.
        CHECK(h.token_id() == 42);
    }

    {
        lifetime::Token a(1);
        lifetime::Token b = std::move(a);
        CHECK(!a.valid());
        CHECK(b.valid());
        CHECK(b.id() == 1);
    }

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("test_token_handle OK\n");
    return 0;
}