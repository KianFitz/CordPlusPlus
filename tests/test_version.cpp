#include <cordpp/cordpp.hpp>

#include <cassert>
#include <print>

int main() {
    assert(cordpp::library_version() == cordpp::version_string);
    assert(cordpp::version_major == 0);
    static_assert(!cordpp::version_string.empty());

    std::println("all tests passed (v{})", cordpp::library_version());
    return 0;
}
