from pathlib import Path
s=Path("open.pro").read_text().split("BUILD_DIR = build")[0].replace("QT += webenginewidgets","QT += widgets gui opengl openglwidgets").replace("CONFIG += debug_and_release \\","CONFIG += release \\")
s+="""
CONFIG -= debug debug_and_release app_bundle
CONFIG += warn_off sdk_no_version_check precompile_header
TARGET = Teacher
QMAKE_APPLE_DEVICE_ARCHS = arm64
QMAKE_MACOSX_DEPLOYMENT_TARGET = 13
DEFINES += Q_WS_MACX QUAZIP_STATIC QT_WEBENGINECORE_LIB QT_WEBENGINEWIDGETS_LIB
ROOT = $$PWD/..
FW = /Applications/OpenBoard.app/Contents/Frameworks
WEB = $$ROOT/usr/include/x86_64-linux-gnu/qt6
INCLUDEPATH += $$WEB $$WEB/QtWebEngineCore $$WEB/QtWebEngineWidgets $$ROOT/quazip-1.4/quazip $$ROOT/poppler-23.06.0/poppler $$ROOT/poppler-23.06.0 /opt/homebrew/opt/openssl/include
LIBS += -F$$FW -framework QtWebEngineCore -framework QtWebEngineWidgets -framework QtWebChannel -framework QtPositioning -framework QtQml -framework QtQuick -framework QtQuickWidgets -framework Foundation -framework Cocoa -framework Carbon -framework AVFoundation -framework CoreMedia $$FW/libcrypto.3.dylib $$FW/libquazip1-qt6.1.4.0.dylib $$FW/libpoppler.129.dylib -lz
LIBS -= -lavformat -lavcodec -lswscale -lswresample -lavutil
LIBS += $$FW/libavformat.58.dylib $$FW/libavcodec.58.dylib $$FW/libswscale.5.dylib $$FW/libswresample.3.dylib $$FW/libavutil.56.dylib
INCLUDEPATH += $$ROOT/ffinclude $$ROOT/lib/QtWebChannel.framework/Headers
QMAKE_LFLAGS += -Wl,-rpath,@executable_path/../Frameworks
QMAKE_CXXFLAGS_RELEASE = -O1 -w
PRECOMPILED_HEADER = $$ROOT/teacherpch.h
RESOURCES += resources/OpenBoard.qrc
OBJECTS_DIR = obj
MOC_DIR = moc
UI_DIR = ui
RCC_DIR = rcc
"""
Path('src/Teacher.pro').write_text(s)
