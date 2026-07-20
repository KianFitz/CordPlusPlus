// The smallest possible program that links against cordpp.
//
// Once the gateway/REST layers land this will become a real "reply to !ping"
// bot. For now it just proves the library links and reports its version.
#include <cordpp/cordpp.hpp>

#include <print>

int main() {
    std::println("CordPlusPlus v{} — scaffold OK", cordpp::library_version());
    return 0;
}
