cmake_minimum_required(VERSION 3.16)

project(FileSystemCourseDesign VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets PrintSupport)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets PrintSupport)

set(PROJECT_SOURCES
    src/main.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/FileManagerWidget.h
    src/FileManagerWidget.cpp
    src/AdvancedToolsWidget.h
    src/AdvancedToolsWidget.cpp
    src/TextFilterWidget.h
    src/TextFilterWidget.cpp
    src/SpamCallWidget.h
    src/SpamCallWidget.cpp
    src/FileAnalyzer.h
    src/FileAnalyzer.cpp
    src/FileToolkit.h
    src/FileToolkit.cpp
    src/TextFilterEngine.h
    src/TextFilterEngine.cpp
    src/SpamCallAnalyzer.h
    src/SpamCallAnalyzer.cpp
)

if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    qt_add_executable(FileSystemCourseDesign
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(FileSystemCourseDesign
        ${PROJECT_SOURCES}
    )
endif()

target_include_directories(FileSystemCourseDesign PRIVATE src)
target_link_libraries(FileSystemCourseDesign PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::PrintSupport)

if(MSVC)
    target_compile_options(FileSystemCourseDesign PRIVATE /utf-8)
endif()

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(FileSystemCourseDesign)
endif()
