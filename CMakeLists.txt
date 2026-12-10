cmake_minimum_required(VERSION 3.16)
project(Kultask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(kultask main.cpp auth.cpp task.cpp reports.cpp gui.cpp)
target_link_libraries(kultask PRIVATE Qt6::Widgets Qt6::Network)
