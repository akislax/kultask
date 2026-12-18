cmake_minimum_required(VERSION 3.16)
project(KultaskServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Network HttpServer)
find_package(PostgreSQL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium>=1.0.15)

add_executable(kultask_server
    src/main.cpp
    src/auth.cpp
    src/users.cpp
    src/tasks.cpp
    src/dates.cpp
    src/password.cpp
)

target_include_directories(kultask_server PRIVATE include)
target_link_libraries(kultask_server PRIVATE Qt6::Core Qt6::Network Qt6::HttpServer PostgreSQL::PostgreSQL PkgConfig::SODIUM)

if(Qt6_VERSION VERSION_GREATER_EQUAL "6.8")
    target_compile_definitions(kultask_server PRIVATE KULTASK_NEW_HTTP_API)
endif()
