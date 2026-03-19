QT += widgets printsupport

CONFIG += c++17
CONFIG += utf8_source
TEMPLATE = app
TARGET = FileSystemCourseDesign

SOURCES += \
    src/FileAnalyzer.cpp \
    src/FileToolkit.cpp \
    src/AdvancedToolsWidget.cpp \
    src/FileManagerWidget.cpp \
    src/main.cpp \
    src/MainWindow.cpp \
    src/SpamCallAnalyzer.cpp \
    src/SpamCallWidget.cpp \
    src/TextFilterEngine.cpp \
    src/TextFilterWidget.cpp

HEADERS += \
    src/FileAnalyzer.h \
    src/FileToolkit.h \
    src/AdvancedToolsWidget.h \
    src/FileManagerWidget.h \
    src/MainWindow.h \
    src/SpamCallAnalyzer.h \
    src/SpamCallWidget.h \
    src/TextFilterEngine.h \
    src/TextFilterWidget.h
