TEMPLATE = lib
TARGET = KikoHold
QT += core gui widgets
CONFIG += plugin c++17
CONFIG -= debug_and_release

!win32-msvc: error("KikoHold requires Qt for Windows (MSVC)")
lessThan(QT_MAJOR_VERSION, 6): error("KikoHold requires Qt 6")
QMAKE_CXXFLAGS += /utf-8 /permissive- /Zc:__cplusplus
INCLUDEPATH += $$PWD/../../Play/Video
LIBS += user32.lib
SOURCES += hold.cpp
HEADERS += binding.h tracks.h
