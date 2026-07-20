// ===========================================================================
// M1 — MessageFlags flag-enum tests (TDD spec, Catch2)
//
// Your job: create include/cordpp/MessageFlags.h so the cases below go from RED
// to GREEN. As with Intents, the bitwise machinery already exists (FlagUtils.h)
// and is generic — this enum only has to DEFINE its bits and OPT IN, the same
// way Permissions does.
//
// CONTRACT — the public API these tests assume:
//
//   namespace cordpp {
//     enum class MessageFlags : uint32 {
//       // A scoped, uint32-backed flag enum. Each enumerator names one flag
//       // from a message object's `flags` field and occupies a single, unique
//       // bit — no two named flags share a bit. (Ultimately every Discord
//       // message flag should be named; the cases below reference this subset.
//       // The bit each flag occupies is fixed by Discord — look them up.)
//       SuppressEmbeds, Ephemeral, Loading,
//       SuppressNotifications, Urgent, /* ...the rest... */
//     };
//
//     // MessageFlags participates in the SAME bitwise combinators as
//     // Permissions (| & ^ ~, the compound forms, and has()) by opting into
//     // the shared bitmask machinery. Do NOT write any per-enum operators.
//   }
//
//   Notes:
//     - The underlying type is uint32: message flags are a fixed-width unsigned
//       bitfield sent over the wire, so the type must not be a plain `int`.
//     - MessageFlags{} is the empty set (no bits set).
//     - has(value, bits): true iff EVERY bit set in `bits` is also set in
//       `value`; has(anything, MessageFlags{}) is therefore always true.
// ===========================================================================

#include <cstdint>

#if __has_include(<cordpp/MessageFlags.h>)
#  include <cordpp/MessageFlags.h>
#  define CORDPP_HAVE_MESSAGEFLAGS 1
#else
#  define CORDPP_HAVE_MESSAGEFLAGS 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_MESSAGEFLAGS

#include <type_traits>

using cordpp::MessageFlags;

namespace {
// Readable aliases for the named bits the tests reference. Declaring these
// also requires the corresponding enumerators to exist.
constexpr auto Suppress = MessageFlags::SuppressEmbeds;
constexpr auto Ephemeral = MessageFlags::Ephemeral;
constexpr auto Loading  = MessageFlags::Loading;
constexpr auto Silent   = MessageFlags::SuppressNotifications;
constexpr auto Urgent   = MessageFlags::Urgent;

// Compile-time contract — the shared operators must be usable here too.

// Named bits are distinct and non-overlapping.
static_assert(Ephemeral != Loading);
static_assert(!has(Ephemeral, Loading));

// Union contains each of its parts (and the whole).
static_assert(has(Ephemeral | Loading, Ephemeral));
static_assert(has(Ephemeral | Loading, Ephemeral | Loading));

// The empty set is contained in everything.
static_assert(has(Ephemeral, MessageFlags{}));

// Intersection / complement / symmetric difference behave as sets.
static_assert(((Ephemeral | Loading) & Ephemeral) == Ephemeral);
static_assert(((Ephemeral | Loading) & Urgent) == MessageFlags{});  // disjoint
static_assert(!has(~Ephemeral, Ephemeral));
static_assert(((Ephemeral | Loading) ^ Loading) == Ephemeral);
} // namespace

TEST_CASE("MessageFlags: underlying type is uint32", "[messageflags]") {
    STATIC_REQUIRE(
        std::is_same_v<std::underlying_type_t<MessageFlags>, std::uint32_t>);
}

TEST_CASE("MessageFlags: opts into the shared bitmask machinery",
          "[messageflags]") {
    // The flags of a deferred, ephemeral slash-command reply, built and queried
    // with the same operators Permissions uses.
    MessageFlags flags{};
    flags |= Ephemeral;
    flags |= Loading;

    CHECK(has(flags, Ephemeral));
    CHECK(has(flags, Ephemeral | Loading));
    CHECK_FALSE(has(flags, Suppress));
    CHECK_FALSE(has(flags, Silent));

    flags &= ~Loading;                 // the reply is no longer "thinking..."
    CHECK_FALSE(has(flags, Loading));
    CHECK(has(flags, Ephemeral));
}

#else // !CORDPP_HAVE_MESSAGEFLAGS

TEST_CASE("MessageFlags: not implemented yet", "[messageflags]") {
    FAIL("create include/cordpp/MessageFlags.h to satisfy the contract at the "
         "top of this file");
}

#endif
