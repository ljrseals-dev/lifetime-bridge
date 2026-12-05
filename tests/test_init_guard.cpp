#include "lifetime/init_guard.hpp"

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        ++failures; \
    } \
} while (0)

int main() {
    std::vector<std::string> log;

    // Success path: commit discards cleanups
    {
        lifetime::InitGuard g;
        g.push([&] { log.push_back("a"); });
        g.push([&] { log.push_back("b"); });
        g.commit();
    }
    CHECK(log.empty());

    // Failure / rollback path: reverse order
    {
        lifetime::InitGuard g;
        g.push([&] { log.push_back("cleanup-1"); });
        g.push([&] { log.push_back("cleanup-2"); });
        g.push([&] { log.push_back("cleanup-3"); });
        // no commit → destructor rolls back
    }
    CHECK(log.size() == 3);
    CHECK(log[0] == "cleanup-3");
    CHECK(log[1] == "cleanup-2");
    CHECK(log[2] == "cleanup-1");

    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("test_init_guard OK\n");
    return 0;
}