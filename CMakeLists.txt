cmake_minimum_required(VERSION 3.16)
project(ShapeGraph VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/utf-8)   # nécessaire pour le texte russe dans le code
endif()

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Sql)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

file(GLOB SOURCES CONFIGURE_DEPENDS *.cpp *.h)
add_executable(ShapeGraph ${SOURCES})
target_link_libraries(ShapeGraph PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Sql)