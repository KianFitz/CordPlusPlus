#include <cordpp/cordpp.hpp>

#include <catch2/catch_test_macros.hpp>

TEST_CASE("library version is reported", "[version]") {
    CHECK(cordpp::library_version() == cordpp::version_string);
    CHECK(cordpp::version_major == 0);
    STATIC_REQUIRE(!cordpp::version_string.empty());
}
