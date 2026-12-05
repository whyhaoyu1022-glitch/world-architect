#include <catch2/catch_test_macros.hpp>

TEST_CASE("The Windows build targets x64 and C++20") {
#ifdef _M_X64
    constexpr bool targetsX64 = true;
#else
    constexpr bool targetsX64 = false;
#endif

    CHECK(targetsX64);
    CHECK(sizeof(void *) == 8);
    CHECK(__cplusplus >= 202002L);
}
