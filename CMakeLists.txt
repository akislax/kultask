cmake_minimum_required(VERSION 3.16)
project(Kultask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(PostgreSQL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium>=1.0.15)

add_executable(kultask
    src/main.cpp
    src/users.cpp
    src/tasks.cpp
    src/dates.cpp
    src/reports.cpp
    src/password.cpp
    src/login_window.cpp
    src/tasks_window.cpp
    src/task_form.cpp
    src/theme.cpp
)
target_include_directories(kultask PRIVATE include)
target_link_libraries(kultask PRIVATE Qt6::Widgets PostgreSQL::PostgreSQL PkgConfig::SODIUM)

qt_add_resources(kultask "icon" PREFIX "/" FILES resources/icon.png)
