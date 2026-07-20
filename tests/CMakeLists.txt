# Catch2 (v3) via vcpkg. `catch_discover_tests` runs each built test binary to
# enumerate its TEST_CASEs and registers each as its own CTest test — which is
# also what makes them appear individually in VS Test Explorer.
find_package(Catch2 3 CONFIG REQUIRED)
include(Catch)

add_executable(cordpp_tests test_version.cpp)
target_link_libraries(cordpp_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_tests)

# M1 Snowflake — RED until include/cordpp/Entities/Snowflake.h satisfies the contract.
add_executable(cordpp_snowflake_tests test_snowflake.cpp)
target_link_libraries(cordpp_snowflake_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_snowflake_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_snowflake_tests)

# M1 Permissions flag enum — RED until include/cordpp/Permissions.h satisfies the contract.
add_executable(cordpp_permissions_tests test_permissions.cpp)
target_link_libraries(cordpp_permissions_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_permissions_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_permissions_tests)
