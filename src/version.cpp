#include <cordpp/cordpp.hpp>

namespace cordpp {

std::string_view library_version() noexcept {
    return version_string;
}

} // namespace cordpp
