cmake_minimum_required(VERSION 3.22)
project(brightness_test LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(CutefishToolkit REQUIRED)
find_package(GTest REQUIRED)
find_package(PkgConfig REQUIRED)
find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
set(SERVICE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../cutefish-services)
add_subdirectory(${SERVICE_DIR}/../common ${CMAKE_CURRENT_BINARY_DIR}/common)
add_executable(brightness_test brightness_test.cpp
    ${SERVICE_DIR}/log.cpp
    ${SERVICE_DIR}/brightness/brightnessmanager.cpp
    ${SERVICE_DIR}/brightness/ddcworker.cpp)
target_include_directories(brightness_test PRIVATE ${SERVICE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(brightness_test PRIVATE cutefish-core-common
    Cutefish::ToolkitBase GTest::gtest_main)
enable_testing()
add_test(NAME brightness_test COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:brightness_test>)
