#include "core/Version.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("The version is the one in CMakeLists.txt", "[version]")
{
    CHECK(cygnus::version().number == CYGNUS_EXPECTED_VERSION);
}

TEST_CASE("The version reads as a player sees it", "[version]")
{
    CHECK(cygnus::describe({ "1.0.0", "beta", "c25ee94", false }) == "1.0.0-beta (c25ee94)");
    CHECK(cygnus::describe({ "1.0.0", "", "c25ee94", true }) == "1.0.0 (c25ee94, uncommitted changes)");
    CHECK(cygnus::describe({ "1.0.0", "", "", false }) == "1.0.0");
}
