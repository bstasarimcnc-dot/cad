cmake_minimum_required(VERSION 3.16)
project(BasitCAD VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)

qt_add_executable(BasitCAD
    src/main.cpp
    src/mainwindow.h src/mainwindow.cpp
    src/canvas.h src/canvas.cpp
    src/dxf.h src/dxf.cpp
    src/shape.h
)

target_link_libraries(BasitCAD PRIVATE Qt6::Widgets Qt6::Gui)

set_target_properties(BasitCAD PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)
