cmake_minimum_required(VERSION 3.16)
project(agentaskpass VERSION 1.0.6 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt6Keychain REQUIRED)

add_executable(agentaskpass src/main.cpp)
target_link_libraries(agentaskpass PRIVATE Qt6::Widgets Qt6Keychain::Qt6Keychain)

install(TARGETS agentaskpass DESTINATION bin)
