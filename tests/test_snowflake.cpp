// ===========================================================================
// M1 — Snowflake tests (TDD spec, Catch2)
//
// Your job: create `include/cordpp/Entities/Snowflake.h` (header-only is fine,
// or split a .cpp and add it to src/CMakeLists.txt) that satisfies the contract
// below. Make these test cases go from RED to GREEN.
//
// CONTRACT — the public API these tests assume:
//
//   namespace cordpp {
//     class Snowflake {
//       constexpr Snowflake() noexcept;                         // value 0
//       explicit constexpr Snowflake(std::uint64_t id) noexcept;
//       [[nodiscard]] constexpr std::uint64_t value() const noexcept;
//       [[nodiscard]] std::string to_string() const;           // decimal id
//       static std::optional<Snowflake> from_string(std::string_view s);
//       [[nodiscard]] std::chrono::sys_time<std::chrono::milliseconds>
//           timestamp() const noexcept;  // (value >> 22) + 1420070400000 ms
//       friend auto operator<=>(const Snowflake&, const Snowflake&) = default;
//     };
//   }
//   // + a std::hash<cordpp::Snowflake> specialization.
//
// Research pointers (no code given on purpose):
//   - Discord epoch offset (1420070400000 ms) and the >>22 timestamp bits
//   - std::chrono::sys_time / sys_time<milliseconds>
//   - defaulted operator<=> for value types (also gives you ==)
//   - specializing std::hash for your own type
//   - std::from_chars for robust, non-throwing string->number parsing
// ===========================================================================

#include <cstdint>

#if __has_include(<cordpp/Entities/Snowflake.h>)
#  include <cordpp/Entities/Snowflake.h>
#  define CORDPP_HAVE_SNOWFLAKE 1
#else
#  define CORDPP_HAVE_SNOWFLAKE 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_SNOWFLAKE

#include <algorithm>
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

using cordpp::Snowflake;
using namespace std::chrono;

namespace {
// A well-known Discord snowflake from the API docs and its decoded time.
constexpr std::uint64_t kKnownId = 175928847299117063ULL;
constexpr std::int64_t  kKnownMs = 1462015105796LL; // 2016-04-30T11:18:25.796Z
constexpr std::int64_t  kEpochMs = 1420070400000LL; // Discord epoch (id 0)

// constexpr requirements — these must hold at compile time.
static_assert(Snowflake{}.value() == 0);
static_assert(Snowflake{42}.value() == 42);
static_assert(Snowflake{1} < Snowflake{2});
static_assert(Snowflake{7} == Snowflake{7});
} // namespace

TEST_CASE("Snowflake: construction and value()", "[snowflake]") {
    CHECK(Snowflake{}.value() == 0);
    CHECK(Snowflake{kKnownId}.value() == kKnownId);
    CHECK(Snowflake{std::uint64_t{0} - 1}.value() == 0xFFFF'FFFF'FFFF'FFFFULL);
}

TEST_CASE("Snowflake: to_string()", "[snowflake]") {
    CHECK(Snowflake{kKnownId}.to_string() == "175928847299117063");
    CHECK(Snowflake{}.to_string() == "0");
}

TEST_CASE("Snowflake: from_string() accepts valid ids", "[snowflake]") {
    auto sf = Snowflake::from_string("175928847299117063");
    REQUIRE(sf.has_value());
    CHECK(sf->value() == kKnownId);

    // round-trip: value -> string -> value
    const Snowflake original{kKnownId};
    auto parsed = Snowflake::from_string(original.to_string());
    REQUIRE(parsed.has_value());
    CHECK(*parsed == original);
}

TEST_CASE("Snowflake: from_string() rejects invalid input", "[snowflake]") {
    CHECK_FALSE(Snowflake::from_string("").has_value());       // empty
    CHECK_FALSE(Snowflake::from_string("abc").has_value());    // non-digits
    CHECK_FALSE(Snowflake::from_string("12x3").has_value());   // trailing junk
    CHECK_FALSE(Snowflake::from_string("-1").has_value());     // negative
    CHECK_FALSE(Snowflake::from_string(" 12").has_value());    // leading space
    CHECK_FALSE(Snowflake::from_string("18446744073709551616") // 2^64, overflow
                    .has_value());
}

TEST_CASE("Snowflake: timestamp() decodes the creation time", "[snowflake]") {
    CHECK(Snowflake{kKnownId}.timestamp()
          == sys_time<milliseconds>{milliseconds{kKnownMs}});
    CHECK(Snowflake{}.timestamp()
          == sys_time<milliseconds>{milliseconds{kEpochMs}});
}

TEST_CASE("Snowflake: ordering, sorting, and container keys", "[snowflake]") {
    std::vector<Snowflake> v{Snowflake{30}, Snowflake{10}, Snowflake{20}};
    std::ranges::sort(v);
    CHECK(v.front() == Snowflake{10});
    CHECK(v.back() == Snowflake{30});
    CHECK(std::ranges::is_sorted(v));

    std::map<Snowflake, int> ordered;
    ordered[Snowflake{2}] = 2;
    ordered[Snowflake{1}] = 1;
    CHECK(ordered.begin()->first == Snowflake{1});

    std::unordered_map<Snowflake, int> hashed;
    hashed[Snowflake{kKnownId}] = 99;
    CHECK(hashed.at(Snowflake{kKnownId}) == 99);
    CHECK(hashed.contains(Snowflake{kKnownId}));
}

#else // !CORDPP_HAVE_SNOWFLAKE

TEST_CASE("Snowflake: not implemented yet", "[snowflake]") {
    FAIL("create include/cordpp/Entities/Snowflake.h to satisfy the contract "
         "at the top of this file");
}

#endif
