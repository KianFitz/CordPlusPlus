# Lightweight assertion-based tests for now — no framework dependency yet.
# We switch to Catch2 (via vcpkg) once there is enough surface to justify it.
add_executable(cordpp_tests test_version.cpp)
target_link_libraries(cordpp_tests PRIVATE cordpp::cordpp)
set_target_properties(cordpp_tests PROPERTIES FOLDER "tests")

add_test(NAME cordpp_tests COMMAND cordpp_tests)
