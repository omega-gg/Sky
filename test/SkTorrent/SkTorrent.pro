include(../Test.pri)

TARGET = TestTorrent

QT += quick network xml svg widgets

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

# NOTE: This creates a graphical application in main.cpp.
DEFINES += TEST_GUI

INCLUDEPATH += ../SkGui \
               $$SK/include/SkGui \
               $$SK/include/SkMedia \
               $$SK/include/SkTorrent \
               $$SK/include/$$QTX \
               $$SK/include/$$QTX/QtCore \
               $$SK/include/$$QTX/QtGui \
               $$SK/include/$$QTX/QtQml \
               $$SK/include/$$QTX/QtQuick

HEADERS += ../SkGui/TestPlayerBackend.h

SOURCES += TestBackendTorrent.cpp \
           TestControllerTorrent.cpp \
           TestDownloadHookTorrent.cpp \
           TestHookTorrent.cpp \
           TestLoaderTorrent.cpp \
           TestTorrent.cpp \
           TestTorrentEngine.cpp

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD -lSkMediaD -lSkTorrentD
} else {
    LIBS += -lSkGui -lSkMedia -lSkTorrent
}
