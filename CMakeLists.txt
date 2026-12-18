cmake_minimum_required(VERSION 3.10)
project(ChatApp)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Threads (required for std::thread on Linux)
find_package(Threads REQUIRED)

# Find Boost: prefer the system component; on modern Boost (>= 1.69)
# boost_system is header-only, so fall back to headers-only usage when
# the component package is not installed.
find_package(Boost 1.70 QUIET COMPONENTS system)
if(Boost_FOUND)
    set(CHAT_BOOST_LIBS Boost::system)
    message(STATUS "Boost system component found - linking Boost::system")
else()
    find_package(Boost 1.70 REQUIRED)
    set(CHAT_BOOST_LIBS Boost::headers)
    message(STATUS "Boost system component not found - using header-only Boost")
endif()

# Add executable for the server
add_executable(chat_server server.cpp)
target_link_libraries(chat_server ${CHAT_BOOST_LIBS} Threads::Threads)

# Add executable for the client
add_executable(chat_client client.cpp)
target_link_libraries(chat_client ${CHAT_BOOST_LIBS} Threads::Threads)

# Integration test binary: drives a running server over real TCP
add_executable(chat_test test_chat.cpp)
target_link_libraries(chat_test ${CHAT_BOOST_LIBS} Threads::Threads)
