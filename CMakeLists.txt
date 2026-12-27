cmake_minimum_required(VERSION 3.16)
project(bookstore CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ============================
# 1. Bookstore 主体逻辑
# ============================

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_library(bookstore_core STATIC ${SOURCES})

target_include_directories(bookstore_core
    PUBLIC include
)

# ============================
# 2. 原有命令行前端
# ============================

add_executable(code frontend/main.cpp)

target_link_libraries(code
    PRIVATE bookstore_core
)

# ============================
# 3. Qt6 图形化前端
# ============================

option(BUILD_GUI "Build Qt GUI" OFF)

if(BUILD_GUI)

    find_package(Qt6 REQUIRED COMPONENTS Widgets)

    add_executable(bookstore_gui
        gui/main.cpp
        gui/bookstore_adapter.hpp
        gui/bookstore_adapter.cpp
        gui/mainwindow.hpp
        gui/mainwindow.cpp
        gui/dialogs/login_dialog.hpp
        gui/dialogs/login_dialog.cpp
        gui/dialogs/register_dialog.hpp
        gui/dialogs/register_dialog.cpp
        gui/dialogs/switch_user_dialog.hpp
        gui/dialogs/switch_user_dialog.cpp
        gui/pages/book_page.hpp
        gui/pages/book_page.cpp
        gui/pages/operations_page.hpp
        gui/pages/operations_page.cpp
        gui/resources/resources.qrc
    )

    # Optional real-backend adapter test; excluded from normal builds.
    add_executable(bookstore_gui_smoke EXCLUDE_FROM_ALL
        gui/tests/adapter_smoke.cpp
        gui/bookstore_adapter.cpp
    )
    target_include_directories(bookstore_gui_smoke PRIVATE gui)
    target_link_libraries(bookstore_gui_smoke PRIVATE bookstore_core)

    set_target_properties(bookstore_gui PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTORCC ON
    )

    target_link_libraries(bookstore_gui
        PRIVATE
        bookstore_core
        Qt6::Widgets
    )

endif()