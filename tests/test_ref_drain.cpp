#include "lifetime/ref_drain.hpp"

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
    lifetime::RefDrain drain;
    CHECK(drain.count() == 0);

    {
        lifetime::RefGuard g1(drain);
        CHECK(drain.count() == 1);
        {
            lifetime::RefGuard g2(drain);
            CHECK(drain.count() == 2);
        }
        CHECK(drain.count() == 1);
    }
    CHECK(drain.count() == 0);

    // Simulate a late work item that must be drained before destroy.
    drain.add_ref();
    std::thread t([&] {
        // pretend work
        drain.release();
    });
    drain.wait_zero();
    t.join();
    CHECK(drain.count() == 0);

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("test_ref_drain OK\n");
    return 0;
}