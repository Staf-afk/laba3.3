cmake_minimum_required(VERSION 3.24)

project(Lab3 LANGUAGES CXX)

add_library(graph STATIC
    src/Input.cpp
)

target_include_directories(graph PUBLIC include)

target_compile_features(graph PUBLIC cxx_std_23)

if(MSVC)
    target_compile_options(graph PUBLIC /utf-8)
endif()

add_executable(lab3
    src/main.cpp
)

target_link_libraries(lab3 PRIVATE graph)

include(CTest)

if(BUILD_TESTING)
    find_package(GTest 1.14 CONFIG QUIET)

    if(NOT GTest_FOUND)
        include(FetchContent)

        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
            GIT_SHALLOW TRUE
        )

        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(lab3_tests
        tests/tests.cpp
    )

    target_link_libraries(
        lab3_tests PRIVATE
        graph
        GTest::gtest_main
    )

    include(GoogleTest)

    gtest_discover_tests(lab3_tests)
endif()

option(BUILD_GUI "Build the Qt 6 application" ON)

if(BUILD_GUI)
    find_package(
        Qt6 6.5 REQUIRED
        COMPONENTS Widgets Concurrent
    )

    qt_add_executable(gui_app WIN32
        gui/main.cpp
        gui/MainWindow.cpp
        gui/GraphCanvas.cpp
        gui/GraphTableModel.cpp
    )

    qt_add_resources(gui_app styles
        PREFIX "/"
        FILES gui/style.qss
    )

    target_link_libraries(
        gui_app PRIVATE
        graph
        Qt6::Widgets
        Qt6::Concurrent
    )
endif()