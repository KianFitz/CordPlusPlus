add_executable(ping_bot ping_bot.cpp)
target_link_libraries(ping_bot PRIVATE cordpp::cordpp)
set_target_properties(ping_bot PROPERTIES FOLDER "examples")
