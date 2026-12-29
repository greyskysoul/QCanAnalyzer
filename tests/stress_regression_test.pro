TEMPLATE = app
TARGET = stress_regression_test
CONFIG += console c++17 release
CONFIG -= app_bundle debug_and_release
QT += core gui widgets
QT -= testlib

DBC_ROOT = $$PWD/../libs/dbclib
QHEXEDIT_ROOT = $$PWD/../libs/qhexedit2/src
INCLUDEPATH += $$PWD/.. $$QHEXEDIT_ROOT $$DBC_ROOT/include $$DBC_ROOT/src
DEFINES += DBC_FIXTURE_DIR=\\\"$$PWD/fixtures\\\"

SOURCES += \
    $$PWD/stress_regression_test.cpp \
    $$PWD/../can/canconnection.cpp \
    $$PWD/../can/canconnectionmanager.cpp \
    $$PWD/../dbc/dbcdatabase.cpp \
    $$PWD/../ui/cansessionwidget.cpp \
    $$PWD/../ui/framesignaldialog.cpp \
    $$QHEXEDIT_ROOT/qhexedit.cpp \
    $$QHEXEDIT_ROOT/chunks.cpp \
    $$QHEXEDIT_ROOT/commands.cpp \
    $$QHEXEDIT_ROOT/color_manager.cpp \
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
    $$PWD/../can/canendpoint.h \
    $$PWD/../can/caninterface.h \
    $$PWD/../can/canmessage.h \
    $$PWD/../can/canconnection.h \
    $$PWD/../can/canconnectionmanager.h \
    $$PWD/../dbc/dbcdatabase.h \
    $$PWD/../ui/cansessionwidget.h \
    $$PWD/../ui/dbcstatusicons.h \
    $$PWD/../ui/framesignaldialog.h \
    $$QHEXEDIT_ROOT/qhexedit.h \
    $$QHEXEDIT_ROOT/chunks.h \
    $$QHEXEDIT_ROOT/commands.h \
    $$QHEXEDIT_ROOT/color_manager.h

RESOURCES += $$PWD/../resources.qrc

FORMS += $$PWD/../ui/cansessionwidget.ui
