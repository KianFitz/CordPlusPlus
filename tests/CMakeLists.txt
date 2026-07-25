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

# M1 Intents flag enum — RED until include/cordpp/Intents.h satisfies the contract.
add_executable(cordpp_intents_tests test_intents.cpp)
target_link_libraries(cordpp_intents_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_intents_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_intents_tests)

# M1 MessageFlags flag enum — RED until include/cordpp/MessageFlags.h satisfies the contract.
add_executable(cordpp_messageflags_tests test_messageflags.cpp)
target_link_libraries(cordpp_messageflags_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_messageflags_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_messageflags_tests)

# M1 JsonField three-state field — RED until include/cordpp/JsonField.h satisfies the contract.
add_executable(cordpp_jsonfield_tests test_jsonfield.cpp)
target_link_libraries(cordpp_jsonfield_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_jsonfield_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_jsonfield_tests)

# M1 User entity + JSON seam — RED until include/cordpp/Json.h and
# include/cordpp/Entities/User.h satisfy the contract.
add_executable(cordpp_user_tests test_user.cpp)
target_link_libraries(cordpp_user_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_user_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_user_tests)

# M1 Role entity — RED until include/cordpp/Entities/Role.h and
# include/cordpp/JsonParsers/Role.h satisfy the contract.
add_executable(cordpp_role_tests test_role.cpp)
target_link_libraries(cordpp_role_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_role_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_role_tests)

# M2 async spine, rung 1 — RED until include/cordpp/Async/Task.h defines
# cordpp::Task<T> + cordpp::sync_wait.
add_executable(cordpp_task_tests test_task.cpp)
target_link_libraries(cordpp_task_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_task_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_task_tests)

# M2 async spine, rung 2+3 — RED until include/cordpp/Rest/Gateway.h defines
# cordpp::GatewayInfo + cordpp::Task<GatewayInfo> cordpp::get_gateway().
# The live case is gated on CORDPP_RUN_NETWORK_TESTS (see test_gateway.cpp).
add_executable(cordpp_gateway_tests test_gateway.cpp)
target_link_libraries(cordpp_gateway_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_gateway_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_gateway_tests)

# M3 gateway, rung 1 — RED until include/cordpp/Gateway/GatewayClient.h defines
# cordpp::Hello + cordpp::GatewayClient (ctor(url) + Task<Hello> Connect()).
# The live case is gated on CORDPP_RUN_NETWORK_TESTS (see test_gateway_ws.cpp).
add_executable(cordpp_gateway_ws_tests test_gateway_ws.cpp)
target_link_libraries(cordpp_gateway_ws_tests PRIVATE cordpp::cordpp Catch2::Catch2WithMain)
set_target_properties(cordpp_gateway_ws_tests PROPERTIES FOLDER "tests")
catch_discover_tests(cordpp_gateway_ws_tests)
