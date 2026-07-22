// ===========================================================================
// M1 — Role entity (TDD spec, Catch2)
//
// The next small increment on the JSON seam proven by User. Everything Role
// needs that User already exercised — a Snowflake id crossing the wire as a
// string, plain std::string / bool / integer fields, the parse<T>/serialize<T>
// seam, operator== round-trips — is reused as-is.
//
// Role introduces exactly ONE new wire wrinkle, and that is the whole point of
// doing it now, on a small struct:
//
//   A Discord Role carries a `permissions` field that is a bitfield of the
//   Permissions enum you already built. On the wire it arrives NOT as a JSON
//   number, but as a JSON STRING containing the bitfield's value in DECIMAL,
//   e.g.  "permissions": "1099780131840".
//
//   The reason is the same one that makes Snowflake a string: a permissions
//   bitmask uses bits beyond 2^32 (there are permission bits above position 40),
//   so a JSON number could not carry it without loss in consumers that use IEEE
//   doubles for numbers. The sample below deliberately grants a permission above
//   bit 32 so that "the whole 64-bit value survives the string" is actually
//   tested, not merely asserted.
//
// Your job: create the struct + whatever glue makes the cases below go
// RED -> GREEN, following the same layering User established.
//
// ---------------------------------------------------------------------------
// CONTRACT
//
// (1) The entity — include/cordpp/Entities/Role.h
//
//   namespace cordpp {
//     struct Role {
//       Snowflake   Id;           // wire "id"          — JSON string, as for User
//       std::string Name;         // wire "name"
//       uint32      Color;        // wire "color"       — integer RGB, 0 = "no color"
//       bool        Hoist;        // wire "hoist"       — shown separately in the list
//       Permissions Perms;        // wire "permissions" — DECIMAL STRING (see above)
//       bool        Managed;      // wire "managed"     — managed by an integration
//       bool        Mentionable;  // wire "mentionable"
//
//       friend bool operator==(const Role&, const Role&) = default;
//     };
//   }
//
//   `Perms` is the cordpp::Permissions enum from <cordpp/Permissions.h> — the
//   same strong bitfield type, not a raw integer. The named bits and the
//   bitmask operators / has() from that header are what the tests below use to
//   inspect it.
//
// (2) The consumer rule stays identical to User:
//       "to JSON a Role, include <cordpp/JsonParsers/Role.h>".
//   That adapter header is what this test includes; how it teaches the seam to
//   read/write the `permissions` string is entirely yours (the spec pins the
//   observable behaviour, not the mechanism).
//
// Behaviour these tests pin:
//   - `id` reads from / writes to a quoted JSON string (already true for User).
//   - `permissions` reads from a quoted DECIMAL string into the Permissions
//     bitfield, preserving every bit — including bits above position 32 — and
//     serializes back OUT as a quoted decimal string, never a bare number.
//   - `color` is an ordinary JSON integer.
//   - Malformed JSON yields an error via the expected, never a throw.
//   - parse -> serialize -> parse reproduces an equal Role.
// ===========================================================================

#include <string>
#include <string_view>

#if __has_include(<cordpp/JsonParsers/Role.h>)
#  include <cordpp/JsonParsers/Role.h>  // Role + its glz::meta + the Permissions/Snowflake adapters
#  include <cordpp/Json.h>              // parse<T>/serialize<T>
#  include <cordpp/Permissions.h>       // Permissions enum + has() / bitmask operators
#  define CORDPP_HAVE_ROLE 1
#else
#  define CORDPP_HAVE_ROLE 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_ROLE

using cordpp::Role;
using cordpp::Permissions;
using cordpp::parse;
using cordpp::serialize;
using cordpp::has;

namespace {

// A real-shaped Role payload. Note `"id"` and `"permissions"` are BOTH quoted
// strings, and the permission set below intentionally includes ModerateMembers
// (bit 40) so the value exceeds 2^32:
//   ViewChannel(1<<10) | SendMessages(1<<11) | ReadMessageHistory(1<<16)
//     | ManageRoles(1<<28) | ModerateMembers(1<<40)
//   = 1024 + 2048 + 65536 + 268435456 + 1099511627776
//   = 1099780131840
constexpr std::string_view kModRole = R"({
    "id": "41771983423143936",
    "name": "Moderators",
    "color": 3447003,
    "hoist": true,
    "permissions": "1099780131840",
    "managed": false,
    "mentionable": true
})";

// An @everyone-shaped role: no color, not hoisted, a modest permission set, and
// crucially it does NOT grant Administrator — so a has() check for it is false.
//   ViewChannel | SendMessages | ReadMessageHistory
//   = 1024 + 2048 + 65536 = 68608
constexpr std::string_view kEveryoneRole = R"({
    "id": "2909267986263572999",
    "name": "@everyone",
    "color": 0,
    "hoist": false,
    "permissions": "68608",
    "managed": false,
    "mentionable": false
})";

// The exact bitfield encoded by kModRole's "permissions" string.
constexpr Permissions kModPerms =
    Permissions::ViewChannel | Permissions::SendMessages |
    Permissions::ReadMessageHistory | Permissions::ManageRoles |
    Permissions::ModerateMembers;

} // namespace

TEST_CASE("Role: parses a full payload", "[role][json]") {
    auto result = parse<Role>(kModRole);
    REQUIRE(result.has_value());

    const Role& r = *result;
    CHECK(r.Id.value() == 41771983423143936ull);  // id arrived as a JSON string
    CHECK(r.Name == "Moderators");
    CHECK(r.Color == 3447003u);
    CHECK(r.Hoist == true);
    CHECK(r.Managed == false);
    CHECK(r.Mentionable == true);
}

TEST_CASE("Role: permissions arrive as a decimal string, whole 64-bit value intact", "[role][json]") {
    auto result = parse<Role>(kModRole);
    REQUIRE(result.has_value());

    const Role& r = *result;

    // Every granted bit survived the string -> bitfield conversion...
    CHECK(has(r.RolePermissions, Permissions::ViewChannel));
    CHECK(has(r.RolePermissions, Permissions::SendMessages));
    CHECK(has(r.RolePermissions, Permissions::ReadMessageHistory));
    CHECK(has(r.RolePermissions, Permissions::ManageRoles));
    // ...including the one above bit 32, which a JSON number could not carry.
    CHECK(has(r.RolePermissions, Permissions::ModerateMembers));

    // And nothing extra crept in: the value equals the exact bit-or.
    CHECK(r.RolePermissions == kModPerms);
}

TEST_CASE("Role: a permission that was not granted reads as absent", "[role][json]") {
    auto result = parse<Role>(kEveryoneRole);
    REQUIRE(result.has_value());

    const Role& r = *result;
    CHECK(has(r.RolePermissions, Permissions::ViewChannel));        // granted
    CHECK_FALSE(has(r.RolePermissions, Permissions::Administrator)); // never granted
    CHECK_FALSE(has(r.RolePermissions, Permissions::ModerateMembers));
}

TEST_CASE("Role: permissions serialize back OUT as a quoted decimal string", "[role][json]") {
    auto result = parse<Role>(kModRole);
    REQUIRE(result.has_value());

    const std::string json = serialize<Role>(*result);

    // The bitfield must appear as the quoted decimal "1099780131840" — a string,
    // not the bare number 1099780131840. Searching the quoted form is independent
    // of key ordering / whitespace.
    CHECK(json.find("\"1099780131840\"") != std::string::npos);
}

TEST_CASE("Role: malformed JSON is an error, not a throw", "[role][json]") {
    constexpr std::string_view broken = R"({ "id": "41771983423143936", "na)";

    auto result = parse<Role>(broken);
    CHECK_FALSE(result.has_value());
}

TEST_CASE("Role: parse -> serialize -> parse round-trips", "[role][json]") {
    auto first = parse<Role>(kModRole);
    REQUIRE(first.has_value());

    const std::string json = serialize<Role>(*first);

    auto second = parse<Role>(json);
    REQUIRE(second.has_value());

    // Compare the structs, not the JSON text: whitespace and key order are the
    // serializer's business, but the data must survive the round-trip intact.
    CHECK(*second == *first);
}

#else // !CORDPP_HAVE_ROLE

TEST_CASE("Role: not implemented yet", "[role][json]") {
    FAIL("create include/cordpp/Entities/Role.h and "
         "include/cordpp/JsonParsers/Role.h to satisfy the contract at the top "
         "of this file");
}

#endif
