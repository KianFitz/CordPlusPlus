// ===========================================================================
// M1 — Three-state field tests (TDD spec, Catch2)
//
// Discord distinguishes THREE states for many object fields, and they mean
// different things on the wire:
//
//     absent  -> the key is not present in the JSON at all
//                 (on PATCH: "leave this field unchanged")
//     null    -> the key is present with a JSON null
//                 (on PATCH: "clear this field")
//     value   -> the key is present with a real value of type T
//                 (on PATCH: "set this field to T")
//
// std::optional<T> collapses the first two together, so it cannot model this.
// JsonField<T> is the type that keeps all three states distinct.
//
// Your job: create include/cordpp/JsonField.h so the cases below go from RED to
// GREEN. HOW you store the three states internally is entirely up to you — this
// spec pins only the public API and the behavior the tests can observe.
//
// CONTRACT — the public API these tests assume:
//
//   namespace cordpp {
//     template <typename T>
//     class JsonField {
//      public:
//       JsonField();                 // constructs the ABSENT state
//       JsonField(std::nullptr_t);   // constructs the NULL  state
//       JsonField(T value);          // constructs the VALUE state (holds `value`)
//
//       // Mutators — reassign a field to any of the three states.
//       JsonField& operator=(T value);          // -> VALUE
//       JsonField& operator=(std::nullptr_t);    // -> NULL
//       void        reset() noexcept;            // -> ABSENT
//
//       // State queries. EXACTLY ONE of these three is true at any time.
//       bool is_absent() const noexcept;
//       bool is_null()   const noexcept;
//       bool has_value() const noexcept;   // true iff VALUE state (present, non-null)
//
//       // The held value. PRECONDITION: has_value() == true. Calling value()
//       // in the absent or null state is a precondition violation (the tests
//       // never do it).
//       const T& value() const;
//     };
//   }
//
//   Notes:
//     - A default-constructed JsonField is ABSENT (the natural "nothing set").
//     - Keep the observers constexpr + noexcept and the state-constructors
//       constexpr where T allows it (the compile-time block below relies on it
//       for T = int). "const/constexpr by default" per CPP_FEATURES.md.
//     - You need not add operator== to satisfy these tests; the cases compare
//       via the state predicates and value().
// ===========================================================================

#include <cstddef>   // std::nullptr_t
#include <string>

#if __has_include(<cordpp/JsonField.h>)
#  include <cordpp/JsonField.h>
#  define CORDPP_HAVE_JSONFIELD 1
#else
#  define CORDPP_HAVE_JSONFIELD 0
#endif

#include <catch2/catch_test_macros.hpp>

#if CORDPP_HAVE_JSONFIELD

using cordpp::JsonField;

namespace {
// Compile-time contract — the three states and their queries must be usable in
// constant expressions (checked with T = int, a literal type).

// Absent: the default state.
static_assert(JsonField<int>{}.is_absent());
static_assert(!JsonField<int>{}.is_null());
static_assert(!JsonField<int>{}.has_value());

// Null: constructed from nullptr.
static_assert(!JsonField<int>{nullptr}.is_absent());
static_assert(JsonField<int>{nullptr}.is_null());
static_assert(!JsonField<int>{nullptr}.has_value());

// Value: constructed from a T; value() reads it back.
static_assert(!JsonField<int>{7}.is_absent());
static_assert(!JsonField<int>{7}.is_null());
static_assert(JsonField<int>{7}.has_value());
static_assert(JsonField<int>{7}.value() == 7);

// Exactly one predicate is true in every state (mutual exclusion).
static_assert(JsonField<int>{}.is_absent()
                  + JsonField<int>{}.is_null()
                  + JsonField<int>{}.has_value() == 1);
static_assert(JsonField<int>{nullptr}.is_absent()
                  + JsonField<int>{nullptr}.is_null()
                  + JsonField<int>{nullptr}.has_value() == 1);
static_assert(JsonField<int>{7}.is_absent()
                  + JsonField<int>{7}.is_null()
                  + JsonField<int>{7}.has_value() == 1);
} // namespace

TEST_CASE("JsonField: default is absent", "[jsonfield]") {
    JsonField<std::string> f;
    CHECK(f.is_absent());
    CHECK_FALSE(f.is_null());
    CHECK_FALSE(f.has_value());
}

TEST_CASE("JsonField: null is distinct from absent", "[jsonfield]") {
    JsonField<std::string> f{nullptr};
    CHECK_FALSE(f.is_absent());
    CHECK(f.is_null());
    CHECK_FALSE(f.has_value());
}

TEST_CASE("JsonField: value holds and returns T", "[jsonfield]") {
    JsonField<std::string> f{std::string{"cordpp"}};
    CHECK_FALSE(f.is_absent());
    CHECK_FALSE(f.is_null());
    CHECK(f.has_value());
    CHECK(f.value() == "cordpp");
}

TEST_CASE("JsonField: all three states are mutually distinct", "[jsonfield]") {
    JsonField<int> absent;
    JsonField<int> null{nullptr};
    JsonField<int> value{42};

    // Each state answers the three predicates differently — no two states
    // report the same triple.
    CHECK((absent.is_absent() && !absent.is_null() && !absent.has_value()));
    CHECK((!null.is_absent() && null.is_null() && !null.has_value()));
    CHECK((!value.is_absent() && !value.is_null() && value.has_value()));
}

TEST_CASE("JsonField: reassignment moves between states", "[jsonfield]") {
    JsonField<int> f;               // absent
    REQUIRE(f.is_absent());

    f = 10;                         // -> value
    CHECK(f.has_value());
    CHECK(f.value() == 10);

    f = nullptr;                    // -> null
    CHECK(f.is_null());
    CHECK_FALSE(f.has_value());

    f = 20;                         // value again, from null
    CHECK(f.has_value());
    CHECK(f.value() == 20);

    f.reset();                      // -> absent
    CHECK(f.is_absent());
    CHECK_FALSE(f.has_value());
    CHECK_FALSE(f.is_null());
}

#else // !CORDPP_HAVE_JSONFIELD

TEST_CASE("JsonField: not implemented yet", "[jsonfield]") {
    FAIL("create include/cordpp/JsonField.h to satisfy the contract at the top "
         "of this file");
}

#endif
