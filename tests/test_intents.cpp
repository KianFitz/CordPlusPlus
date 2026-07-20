// ===========================================================================
// M1 — Gateway Intents flag-enum tests (TDD spec, Catch2)
//
// Your job: create include/cordpp/Intents.h so the cases below go from RED to
// GREEN. The bitwise machinery already exists (FlagUtils.h) and is generic —
// this enum only has to DEFINE its bits and OPT IN to that machinery. HOW you
// opt in is the same mechanism Permissions uses.
//
// CONTRACT — the public API these tests assume:
//
//   namespace cordpp {
//     enum class Intents : uint32 {
//       // A scoped, uint32-backed flag enum. Each enumerator names one Gateway
//       // Intent and occupies a single, unique bit — no two named intents
//       // share a bit. (Ultimately every Discord gateway intent should be
//       // named; the cases below reference this subset. The bit each intent
//       // occupies is fixed by Discord — look them up.)
//       Guilds, GuildMembers, GuildMessages,
//       MessageContent, DirectMessages, /* ...the rest... */
//     };
//
//     // Intents participates in the SAME bitwise combinators as Permissions
//     // (| & ^ ~, the compound forms, and has()) by opting into the shared
//     // bitmask machinery. You should NOT write any per-enum operators here.
//   }
//
//   Notes:
//     - The underlying type is uint32: intents are a fixed-width unsigned
//       bitfield sent over the wire, so the type must not be a plain `int`.
//     - Intents{} is the empty set (no bits set).
//     - has(value, bits): true iff EVERY bit set in `bits` is also set in
//       `value`; has(anything, Intents{}) is therefore always true.
// ===========================================================================

#include <cstdint>

#if __has_include(<cordpp/Intents.h>)
#  include <cordpp/Intents.h>
#  define CORDPP_HAVE_INTENTS 1
#else
#  define CORDPP_HAVE_INTENTS 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_INTENTS

#include <type_traits>

using cordpp::Intents;

namespace {
// Readable aliases for the named bits the tests reference. Declaring these
// also requires the corresponding enumerators to exist.
constexpr auto Guilds   = Intents::Guilds;
constexpr auto Members  = Intents::GuildMembers;
constexpr auto Messages = Intents::GuildMessages;
constexpr auto Content  = Intents::MessageContent;
constexpr auto DMs      = Intents::DirectMessages;

// Compile-time contract — the shared operators must be usable here too.

// Named bits are distinct and non-overlapping.
static_assert(Guilds != Members);
static_assert(!has(Guilds, Members));

// Union contains each of its parts (and the whole).
static_assert(has(Guilds | Messages, Guilds));
static_assert(has(Guilds | Messages, Messages));
static_assert(has(Guilds | Messages, Guilds | Messages));

// The empty set is contained in everything.
static_assert(has(Guilds, Intents{}));

// Intersection / complement / symmetric difference behave as sets.
static_assert(((Guilds | Messages) & Guilds) == Guilds);
static_assert(((Guilds | Messages) & Members) == Intents{});  // disjoint -> empty
static_assert(!has(~Guilds, Guilds));
static_assert(((Guilds | Messages) ^ Messages) == Guilds);
} // namespace

TEST_CASE("Intents: underlying type is uint32", "[intents]") {
    STATIC_REQUIRE(
        std::is_same_v<std::underlying_type_t<Intents>, std::uint32_t>);
}

TEST_CASE("Intents: opts into the shared bitmask machinery", "[intents]") {
    // A realistic "message-reading bot" intent set, built and queried with the
    // same operators Permissions uses.
    Intents wanted{};
    wanted |= Guilds;
    wanted |= Messages;
    wanted |= Content;

    CHECK(has(wanted, Guilds));
    CHECK(has(wanted, Messages | Content));
    CHECK_FALSE(has(wanted, Members));   // privileged intent we didn't ask for
    CHECK_FALSE(has(wanted, DMs));

    wanted &= ~Content;                  // drop the privileged Message Content bit
    CHECK_FALSE(has(wanted, Content));
    CHECK(has(wanted, Guilds | Messages));
}

#else // !CORDPP_HAVE_INTENTS

TEST_CASE("Intents: not implemented yet", "[intents]") {
    FAIL("create include/cordpp/Intents.h to satisfy the contract at the top "
         "of this file");
}

#endif
