cmake_minimum_required(VERSION 3.16)
project(bookstore CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_executable(code ${SOURCES} frontend/main.cpp)
target_include_directories(code PRIVATE include)

# GUI 也只用 frontend/main.cpp，定义 BOOKSTORE_GUI 后编译其中的 Qt 部分。
# 默认关闭，不影响 OJ 的 code 目标。
option(BUILD_GUI "Build Qt GUI" OFF)
if(BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    add_executable(bookstore_gui ${SOURCES} frontend/main.cpp)
    target_include_directories(bookstore_gui PRIVATE include)
    target_compile_definitions(bookstore_gui PRIVATE BOOKSTORE_GUI)
    target_link_libraries(bookstore_gui PRIVATE Qt6::Widgets)
endif()
