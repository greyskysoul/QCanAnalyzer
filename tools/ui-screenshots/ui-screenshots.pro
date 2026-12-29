TEMPLATE = app
TARGET = ui-screenshots

CONFIG += console c++17
CONFIG -= debug debug_and_release debug_and_release_target
CONFIG += release

# The screenshot tool intentionally compiles the debug-only MockCAN adapter
# into a release-optimized build so hardware is never required.
DEFINES += QT_DEBUG

include($$PWD/../../QCanAnalyzer.pri)

SOURCES += \
    $$PWD/main.cpp \
    $$PWD/../../can/mockcanadapter.cpp
HEADERS += $$PWD/../../can/mockcanadapter.h

DEFINES += UI_SCREENSHOT_SOURCE_DIR=\\\"$$PWD\\\"
DEFINES += UI_SCREENSHOT_REPO_ROOT=\\\"$$PWD/../..\\\"
