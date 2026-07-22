// ===========================================================================
// M1 — First entity + JSON seam, end-to-end (TDD spec, Catch2)
//
// This is the vertical slice that turns "a wall of structs" into runnable
// functionality: instead of hand-writing six entity structs and only THEN
// wiring JSON, we wire JSON now against ONE real entity (User) and parse an
// actual Discord payload. Every later entity then becomes a small, verifiable
// step — "define the struct, parse its sample JSON, watch it go green" —
// instead of blind plumbing.
//
// It also de-risks the design that all the other entities will lean on:
//   - the parse<T>/serialize<T> seam (the ONE place glaze is allowed to appear),
//   - how a Snowflake crosses the wire (Discord sends ids as JSON *strings*),
//   - how absent / null fields map onto std::optional.
// Better to discover any of those problems on one struct than on six.
//
// Your job: create two headers so the cases below go RED -> GREEN.
//   glaze is already a dependency (vcpkg.json) and already linked to the
//   cordpp target — you do not need to touch the build for this.
//
// ---------------------------------------------------------------------------
// CONTRACT
//
// (1) The JSON seam — include/cordpp/Json.h
//
//   namespace cordpp {
//     // Parse JSON text into a T. On malformed JSON, or a shape that does not
//     // match T, RETURN an error — never throw, never crash. The error type is
//     // a plain message string for now (it will be upgraded to `discord_error`
//     // when the error-type Task lands; the seam is the only thing that changes).
//     template <typename T>
//     std::expected<T, std::string> parse(std::string_view json);
//
//     // Serialize a T back to compact JSON text.
//     template <typename T>
//     std::string serialize(const T& value);
//   }
//
//   This header is the ONLY place in the library that names glaze. Entities and
//   call sites see std::expected / std::string, nothing else. (CPP_FEATURES.md
//   §0: "JSON behind a seam.")
//
// (2) The first entity — include/cordpp/Entities/User.h
//
//   namespace cordpp {
//     struct User {
//       Snowflake                  id;             // REQUIRED
//       std::string                username;       // REQUIRED
//       std::string                discriminator;  // REQUIRED ("0" for migrated
//                                                  //  accounts; legacy 4-digit tag otherwise)
//       std::optional<std::string> global_name;    // nullable  -> null becomes nullopt
//       std::optional<std::string> avatar;         // nullable  -> null becomes nullopt
//       std::optional<bool>        bot;            // often absent -> missing becomes nullopt
//
//       friend bool operator==(const User&, const User&) = default;
//     };
//   }
//
//   Field <-> JSON key: the wire keys are exactly the member names above
//   (all snake_case already), so a User round-trips under those keys.
//
// Behaviour these tests pin (the "why" the seam exists):
//   - `id` crosses the wire as a JSON STRING ("80351110224678912"), NOT a
//     number. parse must read that string into a Snowflake, and serialize must
//     write it back as a quoted string. (Discord ids exceed 2^53 and would lose
//     precision as JSON numbers — hence strings.) This is the interesting part:
//     teaching the seam how a Snowflake becomes/reads a JSON string.
//   - A key present with JSON `null` (global_name, avatar) parses to an empty
//     optional. A key absent entirely (bot, in payload B) also parses to an
//     empty optional. std::optional collapses those two on purpose — the
//     tri-state JsonField<T> is for PATCH *request* bodies, not received users.
//   - Malformed JSON yields an error via the expected, not an exception.
//   - parse -> serialize -> parse reproduces an equal User (compare the structs,
//     not the strings — key order / whitespace are glaze's business).
//
// HOW you satisfy any of this (glz::meta, custom (de)serializers, reflection)
// is entirely yours. The spec pins the public API and the observable behaviour
// only.
// ===========================================================================

#include <optional>
#include <string>
#include <string_view>

#if __has_include(<cordpp/JsonParsers/User.h>)
#  include <cordpp/JsonParsers/User.h>  // User + its glz::meta + the Snowflake adapter
#  include <cordpp/Json.h>              // parse<T>/serialize<T>
#  define CORDPP_HAVE_USER 1
#else
#  define CORDPP_HAVE_USER 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_USER

using cordpp::User;
using cordpp::parse;
using cordpp::serialize;

namespace {

// A real-shaped Discord User payload: a bot with an avatar and a display name.
// Note `"id"` is a quoted string and `"bot"` is present.
constexpr std::string_view kFullUser = R"({
    "id": "80351110224678912",
    "username": "wumpus",
    "discriminator": "0",
    "global_name": "Wumpus",
    "avatar": "8342729096ea3675442027381ff50dfe",
    "bot": true
})";

// A legacy-tagged user with NO display name and NO avatar (both JSON null), and
// no `"bot"` key at all (absent).
constexpr std::string_view kSparseUser = R"({
    "id": "225336713231204353",
    "username": "legacy",
    "discriminator": "1337",
    "global_name": null,
    "avatar": null
})";

} // namespace

TEST_CASE("User: parses a full Discord payload", "[user][json]") {
    auto result = parse<User>(kFullUser);
    REQUIRE(result.has_value());

    const User& u = *result;
    CHECK(u.Id.value() == 80351110224678912ull);   // id arrived as a JSON string
    CHECK(u.Username == "wumpus");
    CHECK(u.Discriminator == "0");
    REQUIRE(u.DisplayName.has_value());
    CHECK(*u.DisplayName == "Wumpus");
    REQUIRE(u.Avatar.has_value());
    CHECK(*u.Avatar == "8342729096ea3675442027381ff50dfe");
    REQUIRE(u.IsBot.has_value());
    CHECK(*u.IsBot == true);
}

TEST_CASE("User: null fields become empty optionals", "[user][json]") {
    auto result = parse<User>(kSparseUser);
    REQUIRE(result.has_value());

    const User& u = *result;
    CHECK(u.Id.value() == 225336713231204353ull);
    CHECK(u.Username == "legacy");
    CHECK(u.Discriminator == "1337");
    CHECK_FALSE(u.DisplayName.has_value());  // present-but-null -> nullopt
    CHECK_FALSE(u.Avatar.has_value());       // present-but-null -> nullopt
    CHECK_FALSE(u.IsBot.has_value());          // key absent        -> nullopt
}

TEST_CASE("User: malformed JSON is an error, not a throw", "[user][json]") {
    // Truncated object — valid JSON parsers reject it. We must get an error
    // back through the expected, and the call must not throw.
    constexpr std::string_view broken = R"({ "id": "80351110224678912", "usern)";

    auto result = parse<User>(broken);
    CHECK_FALSE(result.has_value());
}

TEST_CASE("User: id serializes as a JSON string", "[user][json]") {
    auto result = parse<User>(kFullUser);
    REQUIRE(result.has_value());

    const std::string json = serialize<User>(*result);

    // The id must appear quoted — i.e. as the string "80351110224678912", not
    // the bare number 80351110224678912. Searching for the quoted form is
    // independent of key ordering.
    CHECK(json.find("\"80351110224678912\"") != std::string::npos);
}

TEST_CASE("User: parse -> serialize -> parse round-trips", "[user][json]") {
    auto first = parse<User>(kFullUser);
    REQUIRE(first.has_value());

    const std::string json = serialize<User>(*first);

    auto second = parse<User>(json);
    REQUIRE(second.has_value());

    // Compare the structs, not the JSON text: whitespace and key order are the
    // serializer's business, but the data must survive the round-trip intact.
    CHECK(*second == *first);
}

#else // !CORDPP_HAVE_USER

TEST_CASE("User: not implemented yet", "[user][json]") {
    FAIL("create include/cordpp/Json.h (the parse<T>/serialize<T> seam) and "
         "include/cordpp/Entities/User.h to satisfy the contract at the top of "
         "this file");
}

#endif
