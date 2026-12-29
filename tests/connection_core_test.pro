TEMPLATE = app
TARGET = connection_core_test
CONFIG += console c++17 release
CONFIG -= app_bundle debug_and_release
QT += core
QT -= gui

INCLUDEPATH += $$PWD/..
SOURCES += \
    $$PWD/connection_core_test.cpp \
    $$PWD/../can/canconnection.cpp \
    $$PWD/../can/canconnectionmanager.cpp
HEADERS += \
    $$PWD/../can/canendpoint.h \
    $$PWD/../can/canconnection.h \
    $$PWD/../can/canconnectionmanager.h \
    $$PWD/../can/caninterface.h \
    $$PWD/../can/canmessage.h
