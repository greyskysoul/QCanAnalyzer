# Shared build definition for the application and tools/ui-screenshots.
# All paths are anchored at $$PWD, which is the repository root (this file's directory).

QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

DEFINES += QT_DEPRECATED_WARNINGS
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000
DEFINES += ADS_STATIC

VERSION = 2.0.0
DEFINES += APP_VERSION=\\\"$$VERSION\\\"

# Application icon (Windows needs .ico format)
win32:RC_ICONS = $$PWD/icon.ico

# ── Dependencies (see BUILD.md / AGENTS.md) ─────────────────────
QHEXEDIT_ROOT = $$PWD/libs/qhexedit2/src
DBC_ROOT = $$PWD/libs/dbclib
ADS_ROOT = $$PWD/libs/Qt-Advanced-Docking-System

!exists($$DBC_ROOT/src/dbcfile.cpp) {
    error("libs/dbclib submodule is missing. Run: git submodule update --init --recursive")
}
!exists($$QHEXEDIT_ROOT/qhexedit.cpp) {
    error("libs/qhexedit2 submodule is missing. Run: git submodule update --init --recursive")
}
!exists($$ADS_ROOT/src/DockManager.cpp) {
    error("libs/Qt-Advanced-Docking-System submodule is missing. Run: git submodule update --init --recursive")
}
!exists($$ADS_ROOT/src/ads_version.h) {
    error("ADS ads_version.h is missing. Run: cp ci/ads_version.h libs/Qt-Advanced-Docking-System/src/ads_version.h")
}

INCLUDEPATH += \
    $$PWD \
    $$QHEXEDIT_ROOT \
    $$DBC_ROOT/include \
    $$DBC_ROOT/src \
    $$ADS_ROOT/src \
    $$PWD/third_party/CandleApiDriver/api \
    $$PWD/third_party/pcan \
    $$PWD/third_party/zcanfd \
    $$PWD/third_party/zcan

# ── Platform libraries and third-party sources ──────────────────
win32 {
    LIBS += -L$$PWD/third_party/zcan -lControlCAN
    LIBS += -L$$PWD/third_party/zcanfd -lControlCANFD_win

    SOURCES += \
        $$PWD/third_party/CandleApiDriver/api/candle.c \
        $$PWD/third_party/CandleApiDriver/api/candle_ctrl_req.c

    LIBS += -lwinusb -lsetupapi -lcfgmgr32 -lole32
}

# ── qt-advanced-docking-system (static, no prebuilt library) ────
SOURCES += \
    $$ADS_ROOT/src/ads_globals.cpp \
    $$ADS_ROOT/src/AutoHideDockContainer.cpp \
    $$ADS_ROOT/src/AutoHideSideBar.cpp \
    $$ADS_ROOT/src/AutoHideTab.cpp \
    $$ADS_ROOT/src/DockAreaTabBar.cpp \
    $$ADS_ROOT/src/DockAreaTitleBar.cpp \
    $$ADS_ROOT/src/DockAreaWidget.cpp \
    $$ADS_ROOT/src/DockComponentsFactory.cpp \
    $$ADS_ROOT/src/DockContainerWidget.cpp \
    $$ADS_ROOT/src/DockFocusController.cpp \
    $$ADS_ROOT/src/DockingStateReader.cpp \
    $$ADS_ROOT/src/DockManager.cpp \
    $$ADS_ROOT/src/DockOverlay.cpp \
    $$ADS_ROOT/src/DockSplitter.cpp \
    $$ADS_ROOT/src/DockWidget.cpp \
    $$ADS_ROOT/src/DockWidgetTab.cpp \
    $$ADS_ROOT/src/ElidingLabel.cpp \
    $$ADS_ROOT/src/FloatingDockContainer.cpp \
    $$ADS_ROOT/src/FloatingDragPreview.cpp \
    $$ADS_ROOT/src/IconProvider.cpp \
    $$ADS_ROOT/src/PushButton.cpp \
    $$ADS_ROOT/src/ResizeHandle.cpp

HEADERS += \
    $$ADS_ROOT/src/ads_globals.h \
    $$ADS_ROOT/src/AutoHideDockContainer.h \
    $$ADS_ROOT/src/AutoHideSideBar.h \
    $$ADS_ROOT/src/AutoHideTab.h \
    $$ADS_ROOT/src/DockAreaTabBar.h \
    $$ADS_ROOT/src/DockAreaTitleBar.h \
    $$ADS_ROOT/src/DockAreaTitleBar_p.h \
    $$ADS_ROOT/src/DockAreaWidget.h \
    $$ADS_ROOT/src/DockComponentsFactory.h \
    $$ADS_ROOT/src/DockContainerWidget.h \
    $$ADS_ROOT/src/DockFocusController.h \
    $$ADS_ROOT/src/DockingStateReader.h \
    $$ADS_ROOT/src/DockManager.h \
    $$ADS_ROOT/src/DockOverlay.h \
    $$ADS_ROOT/src/DockSplitter.h \
    $$ADS_ROOT/src/DockWidget.h \
    $$ADS_ROOT/src/DockWidgetTab.h \
    $$ADS_ROOT/src/ElidingLabel.h \
    $$ADS_ROOT/src/FloatingDockContainer.h \
    $$ADS_ROOT/src/FloatingDragPreview.h \
    $$ADS_ROOT/src/IconProvider.h \
    $$ADS_ROOT/src/PushButton.h \
    $$ADS_ROOT/src/ResizeHandle.h

RESOURCES += \
    $$ADS_ROOT/src/ads.qrc \
    $$PWD/resources.qrc

# ── Application sources (entry points are supplied by each .pro) ─
SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/can/canmanager.cpp \
    $$PWD/can/canconnection.cpp \
    $$PWD/can/canconnectionmanager.cpp \
    $$PWD/dbc/dbcdatabase.cpp \
    $$PWD/persistence/persistenceutil.cpp \
    $$PWD/persistence/workspacefile.cpp \
    $$PWD/persistence/sessionmanager.cpp \
    $$PWD/can/zcanfdadapter.cpp \
    $$PWD/ui/cansessionwidget.cpp \
    $$PWD/ui/framesignaldialog.cpp \
    $$PWD/ui/persistencecontroller.cpp \
    $$PWD/ui/endpointresolutiondialog.cpp \
    $$PWD/ui/sessionmanagerdialog.cpp \
    $$PWD/ui/welcomewidget.cpp \
    $$PWD/ui/sessionconfigdialog.cpp \
    $$QHEXEDIT_ROOT/qhexedit.cpp \
    $$QHEXEDIT_ROOT/chunks.cpp \
    $$QHEXEDIT_ROOT/commands.cpp \
    $$QHEXEDIT_ROOT/color_manager.cpp

HEADERS += \
    $$PWD/mainwindow.h \
    $$PWD/can/canmessage.h \
    $$PWD/can/caninterface.h \
    $$PWD/can/canendpoint.h \
    $$PWD/can/canconnection.h \
    $$PWD/can/canconnectionmanager.h \
    $$PWD/can/canmanager.h \
    $$PWD/can/sessionviewconfig.h \
    $$PWD/can/zcanfdadapter.h \
    $$PWD/dbc/dbcdatabase.h \
    $$PWD/persistence/persistenceutil.h \
    $$PWD/persistence/workspacefile.h \
    $$PWD/persistence/sessionmanager.h \
    $$PWD/ui/cansessionwidget.h \
    $$PWD/ui/dbcstatusicons.h \
    $$PWD/ui/framesignaldialog.h \
    $$PWD/ui/persistencecontroller.h \
    $$PWD/ui/endpointresolutiondialog.h \
    $$PWD/ui/sessionmanagerdialog.h \
    $$PWD/ui/welcomewidget.h \
    $$PWD/ui/sessionconfigdialog.h \
    $$PWD/ui/materialstyle.h \
    $$QHEXEDIT_ROOT/qhexedit.h \
    $$QHEXEDIT_ROOT/chunks.h \
    $$QHEXEDIT_ROOT/commands.h \
    $$QHEXEDIT_ROOT/color_manager.h

# dbclib sources (compiled directly by qmake, no CMake)
SOURCES += \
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
    $$DBC_ROOT/include/dbc/attribute.h \
    $$DBC_ROOT/include/dbc/dbcfile.h \
    $$DBC_ROOT/include/dbc/dbcmessage.h \
    $$DBC_ROOT/include/dbc/envvar.h \
    $$DBC_ROOT/include/dbc/isampleobserver.h \
    $$DBC_ROOT/include/dbc/message.h \
    $$DBC_ROOT/include/dbc/network.h \
    $$DBC_ROOT/include/dbc/node.h \
    $$DBC_ROOT/include/dbc/signal.h \
    $$DBC_ROOT/include/dbc/signalgroup.h \
    $$DBC_ROOT/include/dbc/signalobserver.h

# ── Platform adapters ───────────────────────────────────────────
win32 {
    SOURCES += \
        $$PWD/can/pcanadapter.cpp \
        $$PWD/can/gsusbadapter.cpp \
        $$PWD/can/zcanadapter.cpp

    HEADERS += \
        $$PWD/can/pcanadapter.h \
        $$PWD/can/gsusbadapter.h \
        $$PWD/can/zcanadapter.h

    # ZCANFD: Windows runtime needs ControlCANFD.dll next to the exe or in third_party/zcanfd/
    # ZCAN:   Windows runtime needs ControlCAN.dll next to the exe or in third_party/zcan/
    LIBS += -L$$PWD/third_party/zcanfd
    LIBS += -L$$PWD/third_party/zcan
}

# ── Linux adapters ──────────────────────────────────────────────
unix:!macx {
    SOURCES += \
        $$PWD/can/socketcanadapter.cpp

    HEADERS += \
        $$PWD/can/socketcanadapter.h

    # ZCANFD: Linux static library
    LIBS += -L$$PWD/third_party/zcanfd -lControlCANFD -lusb

    # SocketCAN needs the socket library; ADS needs xcb and private Qt QPA headers.
    LIBS += -lxcb
    QT += gui-private

    SOURCES += \
        $$ADS_ROOT/src/linux/FloatingWidgetTitleBar.cpp

    HEADERS += \
        $$ADS_ROOT/src/linux/FloatingWidgetTitleBar.h
}

# MockCAN is compiled only for debug builds of the application. The screenshot
# tool explicitly adds can/mockcanadapter.cpp in its own .pro with QT_DEBUG.
CONFIG(debug, debug|release) {
    SOURCES += \
        $$PWD/can/mockcanadapter.cpp

    HEADERS += \
        $$PWD/can/mockcanadapter.h
}

FORMS += \
    $$PWD/mainwindow.ui \
    $$PWD/ui/welcomewidget.ui \
    $$PWD/ui/sessionconfigdialog.ui \
    $$PWD/ui/cansessionwidget.ui

TRANSLATIONS += \
    $$PWD/QCanAnalyzer_zh_CN.ts \
    $$PWD/QCanAnalyzer_en_US.ts
