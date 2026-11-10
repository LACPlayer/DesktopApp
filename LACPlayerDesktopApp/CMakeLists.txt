cmake_minimum_required(VERSION 3.16)

project(LACPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

qt_add_executable(
    LACPlayer
    src/main.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
)

target_include_directories(LACPlayer PRIVATE
    src/ui
)

target_link_libraries(LACPlayer PRIVATE
    Qt6::Widgets
)