// NEXUSWAVE-NODE-MONITOR - tests of the core.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.

#include <cstdio>

#include "../core/reading.hpp"

static int failures = 0;
#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("FAIL line %d: %s\n", __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

int main() {
    const nexuswave::Reading reading{"pilot", 9.5F, nexuswave::Origin::kCalculated};
    CHECK(nexuswave::over_limit(reading, 9.0F));
    CHECK(!nexuswave::over_limit(reading, 10.0F));
    CHECK(std::string(nexuswave::origin_name(reading.origin)) == "calculated");
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
