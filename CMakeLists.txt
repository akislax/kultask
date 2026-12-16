cmake_minimum_required(VERSION 3.16)
project(Kultask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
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

target_link_libraries(kultask PRIVATE Qt6::Widgets PkgConfig::SODIUM)

install(TARGETS kultask DESTINATION bin)
install(FILES resources/kultask.desktop DESTINATION share/applications)
install(FILES resources/icon.png DESTINATION share/icons/hicolor/256x256/apps RENAME kultask.png)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "kultask")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_CONTACT "Maksim Kulikov")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Personal task management system")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-qpa-plugins")
set(CPACK_DEBIAN_FILE_NAME "kultask.deb")

include(CPack)
