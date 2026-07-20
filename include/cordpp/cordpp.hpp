// CordPlusPlus — umbrella header.
//
// Include <cordpp/cordpp.hpp> to pull in the public surface of the library.
// For now this is intentionally small; subsystem headers will be added here
// as they land (see the roadmap in README.md).
#ifndef CORDPP_CORDPP_HPP
#define CORDPP_CORDPP_HPP

#include <cordpp/version.hpp>

/// The root namespace for everything in the library.
namespace cordpp {

/// Returns the human-readable library version, e.g. "0.1.0".
[[nodiscard]] std::string_view library_version() noexcept;

} // namespace cordpp

#endif // CORDPP_CORDPP_HPP
