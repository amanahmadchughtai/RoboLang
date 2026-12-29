cmake_minimum_required(VERSION 3.16)
project(RoboLang VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Compiler core: plain C++, independent from Qt.
add_library(robolang_core STATIC
    src/core/Compiler.cpp
    src/core/Lexer.cpp
    src/core/Parser.cpp
    src/core/Semantic.cpp
    src/core/Simulator.cpp
    src/core/Tree.cpp)

add_executable(robolang src/cli/main.cpp)
target_link_libraries(robolang PRIVATE robolang_core)

add_executable(robolang_tests tests/test_main.cpp)
target_link_libraries(robolang_tests PRIVATE robolang_core)

enable_testing()
add_test(NAME robolang_tests COMMAND robolang_tests)

add_executable(robolang_random tests/test_random.cpp)
target_link_libraries(robolang_random PRIVATE robolang_core)
add_test(NAME robolang_random COMMAND robolang_random 20000)

# Desktop interface: built only when Qt 6 or Qt 5 is available.
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets QUIET)
if(QT_FOUND)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    add_executable(robolang_gui WIN32
        src/gui/main.cpp
        src/gui/MainWindow.cpp
        src/gui/MainWindowLayout.cpp
        src/gui/GridView.cpp
        src/gui/CodeEditor.cpp
        src/gui/SimulatorPanel.cpp
        src/gui/Theme.cpp)
    target_link_libraries(robolang_gui PRIVATE robolang_core Qt${QT_VERSION_MAJOR}::Widgets)
    add_custom_command(TARGET robolang_gui POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/samples" "$<TARGET_FILE_DIR:robolang_gui>/samples"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/images" "$<TARGET_FILE_DIR:robolang_gui>/images")

    # Windows: put the Qt files next to the program, so it starts with a double-click.
    if(MSVC)
        find_program(WINDEPLOYQT windeployqt HINTS "${Qt${QT_VERSION_MAJOR}_DIR}/../../../bin")
        if(WINDEPLOYQT)
            add_custom_command(TARGET robolang_gui POST_BUILD
                COMMAND "${WINDEPLOYQT}" --no-translations --no-compiler-runtime --no-opengl-sw
                        --no-system-d3d-compiler --verbose 0 "$<TARGET_FILE:robolang_gui>")
        endif()
    endif()

    # Optional interface check: cmake -DROBOLANG_GUI_TESTS=ON
    option(ROBOLANG_GUI_TESTS "Build the automatic check of the interface" OFF)
    if(ROBOLANG_GUI_TESTS)
        find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)
        add_executable(robolang_gui_tests
            tests/test_gui.cpp
            src/gui/MainWindow.cpp
            src/gui/MainWindowLayout.cpp
            src/gui/GridView.cpp
            src/gui/CodeEditor.cpp
            src/gui/SimulatorPanel.cpp
            src/gui/Theme.cpp)
        target_link_libraries(robolang_gui_tests PRIVATE
            robolang_core Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Test)
        add_dependencies(robolang_gui_tests robolang_gui)
        add_test(NAME robolang_gui_tests COMMAND robolang_gui_tests)
    endif()
else()
    message(STATUS "Qt was not found: building the console compiler and tests only")
endif()
