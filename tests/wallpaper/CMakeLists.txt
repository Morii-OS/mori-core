cmake_minimum_required(VERSION 3.22)
project(wallpaper_test LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(CutefishToolkit REQUIRED)
find_package(GTest REQUIRED)
set(SERVICE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../cutefish-services)
add_executable(wallpaper_test wallpaper_test.cpp
    ${SERVICE_DIR}/appearance/wallpapermanager.cpp)
target_include_directories(wallpaper_test PRIVATE ${SERVICE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(wallpaper_test PRIVATE Cutefish::ToolkitBase GTest::gtest_main)
enable_testing()
# No dbus-run-session here, because WallpaperManager is the part that decides which file is showing
# and it touches no bus: it reads files and one settings file. ThemeManager is what puts it on
# org.cutefish.Services.Appearance, and that layer is a signature and a delegation with nothing of
# its own to get wrong beyond the strings in org.cutefish.Appearance.xml.
add_test(NAME wallpaper_test COMMAND $<TARGET_FILE:wallpaper_test>)
