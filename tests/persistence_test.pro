TEMPLATE = app
TARGET = persistence_test
CONFIG += console c++17 release
CONFIG -= app_bundle debug_and_release
QT += core
QT -= gui testlib

DEFINES += APP_VERSION=\\\"1.1.0\\\"
INCLUDEPATH += $$PWD/..

SOURCES += \
    $$PWD/persistence_test.cpp \
    $$PWD/../persistence/persistenceutil.cpp \
    $$PWD/../persistence/workspacefile.cpp \
    $$PWD/../persistence/sessionmanager.cpp

HEADERS += \
    $$PWD/../can/sessionviewconfig.h \
    $$PWD/../can/canendpoint.h \
    $$PWD/../persistence/persistenceutil.h \
    $$PWD/../persistence/workspacefile.h \
    $$PWD/../persistence/sessionmanager.h
