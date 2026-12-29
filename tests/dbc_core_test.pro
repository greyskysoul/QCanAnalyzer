TEMPLATE = app
TARGET = dbc_core_test
CONFIG += console c++17 release
CONFIG -= app_bundle debug_and_release
QT += core
QT -= gui

DBC_ROOT = $$PWD/../libs/dbclib
INCLUDEPATH += $$PWD/.. $$DBC_ROOT/include $$DBC_ROOT/src
DEFINES += DBC_FIXTURE_DIR=\\\"$$PWD/fixtures\\\"

SOURCES += \
    $$PWD/dbc_core_test.cpp \
    $$PWD/../dbc/dbcdatabase.cpp \
    $$DBC_ROOT/src/attribute.cpp \
    $$DBC_ROOT/src/network.cpp \
    $$DBC_ROOT/src/envvar.cpp \
    $$DBC_ROOT/src/node.cpp \
    $$DBC_ROOT/src/message.cpp \
    $$DBC_ROOT/src/signal.cpp \
    $$DBC_ROOT/src/signalgroup.cpp \
    $$DBC_ROOT/src/dbcscanner.cpp \
    $$DBC_ROOT/src/dbcparser.cpp \
    $$DBC_ROOT/src/dbcflexer.cpp \
    $$DBC_ROOT/src/dbcfile.cpp \
    $$DBC_ROOT/src/dbchelper.cpp \
    $$DBC_ROOT/src/dbcmessage.cpp \
    $$DBC_ROOT/src/signalobserver.cpp

HEADERS += \
    $$PWD/../dbc/dbcdatabase.h \
    $$PWD/../can/canmessage.h
