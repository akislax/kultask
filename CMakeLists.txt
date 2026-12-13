cmake_minimum_required(VERSION 3.16)
project(Kultask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SODIUM REQUIRED IMPORTED_TARGET libsodium>=1.0.15)

add_executable(kultask main.cpp auth.cpp calendar.cpp gui.cpp hash.cpp reports.cpp task.cpp)
target_link_libraries(kultask PRIVATE Qt6::Core Qt6::Widgets PkgConfig::SODIUM)

qt_add_resources(kultask "theme" PREFIX "/kultask" FILES background.png icon.png)
