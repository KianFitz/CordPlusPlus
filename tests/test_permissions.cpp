// ===========================================================================
// M1 — Permissions flag-enum tests (TDD spec, Catch2)
//
// Your job: create include/cordpp/Permissions.h (plus whatever
// supporting header you want for the bitwise machinery) so the cases below go
// from RED to GREEN. HOW the operators are implemented is entirely up to you —
// this spec pins only the public API and the behavior the tests can observe.
//
// CONTRACT — the public API these tests assume:
//
//   namespace cordpp {
//     enum class Permissions : uint64 {
//       // A scoped, uint64-backed flag enum. Each enumerator names one
//       // distinct Discord permission and occupies a single, unique bit — no
//       // two named permissions share a bit. (Ultimately every Discord
//       // permission should be named; the cases below reference this subset.)
//       ViewChannel, SendMessages, KickMembers,
//       BanMembers, Administrator, /* ...the rest... */
//     };
//
//     // Bitwise combinators over Permissions. All constexpr + noexcept.
//     // |  -> union of two permission sets      (returns Permissions)
//     // &  -> intersection                       (returns Permissions)
//     // ^  -> symmetric difference               (returns Permissions)
//     // ~  -> complement                         (returns Permissions)
//     // |=  &=  ^=  -> the in-place compound forms
//
//     // has(value, bits): true iff EVERY bit set in `bits` is also set in
//     // `value`. It follows that has(anything, Permissions{}) is always true.
//     constexpr bool has(Permissions value, Permissions bits) noexcept;
//   }
//
//   Notes:
//     - Permissions{} is the empty set (no bits set).
//     - Scoped enums already give you == and <=>, so you need not write any
//       comparison operators yourself.
// ===========================================================================

#include <cstdint>

#if __has_include(<cordpp/Permissions.h>)
#  include <cordpp/Permissions.h>
#  define CORDPP_HAVE_PERMISSIONS 1
#else
#  define CORDPP_HAVE_PERMISSIONS 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_PERMISSIONS

#include <type_traits>

using cordpp::Permissions;

namespace {
// Readable aliases for the named bits the tests reference. Declaring these
// also requires the corresponding enumerators to exist.
constexpr auto View  = Permissions::ViewChannel;
constexpr auto Send  = Permissions::SendMessages;
constexpr auto Kick  = Permissions::KickMembers;
constexpr auto Ban   = Permissions::BanMembers;
constexpr auto Admin = Permissions::Administrator;

// Compile-time contract — the operators must be usable in constant expressions.

// Named bits are distinct and non-overlapping.
static_assert(Kick != Ban);
static_assert(!has(Kick, Ban));
static_assert(!has(Ban, Kick));

// Union contains each of its parts (and the whole).
static_assert(has(Kick | Ban, Kick));
static_assert(has(Kick | Ban, Ban));
static_assert(has(Kick | Ban, Kick | Ban));

// A single-bit set does not contain a two-bit set.
static_assert(!has(Kick, Kick | Ban));

// The empty set is contained in everything.
static_assert(has(Kick, Permissions{}));
static_assert(has(Permissions{}, Permissions{}));

// Intersection.
static_assert(((Kick | Ban) & Kick) == Kick);
static_assert(((Kick | Ban) & Admin) == Permissions{});  // disjoint -> empty

// Complement.
static_assert(!has(~Kick, Kick));
static_assert(has(~Kick, Ban));

// Symmetric difference.
static_assert(((Kick | Ban) ^ Ban) == Kick);
static_assert((Kick ^ Kick) == Permissions{});
} // namespace

TEST_CASE("Permissions: underlying type is uint64", "[permissions]") {
    STATIC_REQUIRE(
        std::is_same_v<std::underlying_type_t<Permissions>, std::uint64_t>);
}

TEST_CASE("Permissions: union and has()", "[permissions]") {
    CHECK(has(Kick | Ban, Kick));
    CHECK(has(Kick | Ban, Ban));
    CHECK_FALSE(has(Kick, Ban));

    CHECK(has(Kick | Ban, Kick | Ban));       // contains the whole set
    CHECK_FALSE(has(Kick, Kick | Ban));       // one bit != both bits

    CHECK(has(View | Send | Kick, Send));     // combine more than two
    CHECK_FALSE(has(View | Send, Kick));
}

TEST_CASE("Permissions: intersection and complement", "[permissions]") {
    CHECK(((Kick | Ban) & Kick) == Kick);
    CHECK(((Kick | Ban) & Admin) == Permissions{});  // disjoint -> empty

    CHECK_FALSE(has(~Kick, Kick));   // Kick cleared in its own complement
    CHECK(has(~Kick, Ban));          // an unrelated bit survives

    // Clear a single bit by intersecting with a complement.
    CHECK(has((Kick | Ban) & ~Kick, Ban));
    CHECK_FALSE(has((Kick | Ban) & ~Kick, Kick));
}

TEST_CASE("Permissions: symmetric difference", "[permissions]") {
    CHECK(((Kick | Ban) ^ Ban) == Kick);   // toggling Ban off leaves Kick
    CHECK((Kick ^ Kick) == Permissions{});  // toggling a bit against itself clears
}

TEST_CASE("Permissions: compound assignment", "[permissions]") {
    Permissions p{};
    CHECK(p == Permissions{});

    p |= Kick;
    p |= Ban;
    CHECK(has(p, Kick | Ban));

    p &= ~Kick;                 // clear Kick, keep Ban
    CHECK_FALSE(has(p, Kick));
    CHECK(has(p, Ban));

    p ^= Ban;                   // toggle Ban back off -> empty
    CHECK(p == Permissions{});
}

#else // !CORDPP_HAVE_PERMISSIONS

TEST_CASE("Permissions: not implemented yet", "[permissions]") {
    FAIL("create include/cordpp/Entities/Permissions.h to satisfy the contract "
         "at the top of this file");
}

#endif
