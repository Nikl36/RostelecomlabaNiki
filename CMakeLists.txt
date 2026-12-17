cmake_minimum_required(VERSION 3.16)
project(ShapeSceneLab VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Widgets Sql QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 REQUIRED COMPONENTS Widgets Sql)
endif()

set(PROJECT_SOURCES
    main.cpp
    ShapeTypes.h
    DatabaseManager.h
    DatabaseManager.cpp
    ShapeCountDelegate.h
    ShapeCountDelegate.cpp
    GraphicsItems.h
    GraphicsItems.cpp
    MainWindow.h
    MainWindow.cpp
)

if(Qt6_FOUND)
    qt_add_executable(ShapeSceneLab MANUAL_FINALIZATION ${PROJECT_SOURCES})
    target_link_libraries(ShapeSceneLab PRIVATE Qt6::Widgets Qt6::Sql)
    qt_finalize_executable(ShapeSceneLab)
else()
    add_executable(ShapeSceneLab ${PROJECT_SOURCES})
    target_link_libraries(ShapeSceneLab PRIVATE Qt5::Widgets Qt5::Sql)
endif()
