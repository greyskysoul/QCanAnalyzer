TEMPLATE = app
TARGET = QCanAnalyzer

include($$PWD/QCanAnalyzer.pri)

SOURCES += $$PWD/main.cpp

# ── Deployment rules ────────────────────────────────────────────
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

# ── Runtime DLL notes (Windows) ─────────────────────────────────
# Copy these DLLs next to QCanAnalyzer.exe:
#   third_party/pcan/PCANBasic.dll       - PCAN adapter
#   third_party/zcanfd/ControlCANFD.dll  - ZCANFD adapter
#   third_party/zcan/ControlCAN.dll      - ZCAN adapter
# Qt Creator's Deployment step can also copy them automatically.
