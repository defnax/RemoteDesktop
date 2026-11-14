# RetroShare VNC Viewer: standalone viewer started by the Remote Desktop plugin.
# Needs only Qt (Widgets) and LibVNCClient, no RetroShare headers or libraries.
#   cd viewer && qmake RetroShareVNCViewer.pro && mingw32-make   (or make)
# Copy the resulting RetroShareVNCViewer(.exe) next to RemoteDesktop.dll.
QT += core gui widgets network
CONFIG += c++17
CONFIG -= debug_and_release
TEMPLATE = app
TARGET = RetroShareVNCViewer
DESTDIR = bin
OBJECTS_DIR = obj
MOC_DIR = moc
INCLUDEPATH += $$PWD $$PWD/../src
SOURCES += main.cpp ViewerWindow.cpp VncClient.cpp SystemKeys.cpp \
           ../src/DesktopView.cpp ../src/ChatWindow.cpp
HEADERS += ViewerWindow.h VncClient.h SystemKeys.h \
           ../src/DesktopView.h ../src/ChatWindow.h ../src/RsVncProtocol.h
lessThan(QT_MAJOR_VERSION, 5): error("Qt 5.12+ or Qt 6.2+ is required")
!isEmpty(LIBVNC_BUILD_DIR) {
    isEmpty(LIBVNC_SOURCE_DIR): LIBVNC_SOURCE_DIR = $$PWD/../third_party/libvncserver
    INCLUDEPATH += $$LIBVNC_SOURCE_DIR/include $$LIBVNC_BUILD_DIR/include
    LIBS += -L$$quote($$LIBVNC_BUILD_DIR) -lvncclient
    isEmpty(LIBVNC_EXTRA_LIBS): LIBVNC_EXTRA_LIBS = -lssl -lcrypto -ljpeg -lpng16 -llzo2 -lz
    LIBS += $$LIBVNC_EXTRA_LIBS
} else {
    CONFIG += link_pkgconfig
    PKGCONFIG += libvncclient
}
win32 {
    CONFIG += windows
    DEFINES += WIN32_LEAN_AND_MEAN
    LIBS += -luser32 -lws2_32
    win32-g++: LIBS += -lwinpthread
}
macx: CONFIG -= app_bundle
