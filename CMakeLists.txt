cmake_minimum_required(VERSION 3.10)
project(ChatApp)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Threads (required for std::thread on Linux)
find_package(Threads REQUIRED)

# Find Boost libraries
find_package(Boost 1.70 REQUIRED COMPONENTS system)

# Add executable for the server
add_executable(chat_server server.cpp)
target_link_libraries(chat_server Boost::system Threads::Threads)

# Add executable for the client
add_executable(chat_client client.cpp)
target_link_libraries(chat_client Boost::system Threads::Threads)

# Integration test binary: drives a running server over real TCP
add_executable(chat_test test_chat.cpp)
target_link_libraries(chat_test Boost::system Threads::Threads)
