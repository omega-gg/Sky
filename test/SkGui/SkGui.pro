include(../Test.pri)

TARGET = TestGui

QT += quick network xml svg widgets

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

# NOTE: This creates a graphical application in main.cpp.
DEFINES += TEST_GUI

INCLUDEPATH += $$SK/include/SkGui

HEADERS += TestBackend.h

SOURCES += TestBackendNet.cpp \
           TestBookmarkTrack.cpp \
           TestChapter.cpp \
           TestControllerPlaylist.cpp \
           TestControllerPlaylistData.cpp \
           TestControllerPlaylistLoad.cpp \
           TestLibraryFolder.cpp \
           TestLoaderPlaylist.cpp \
           TestPlaylist.cpp \
           TestSubtitle.cpp \
           TestTabTrack.cpp \
           TestTabsTrack.cpp \
           TestTrack.cpp

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD
} else {
    LIBS += -lSkGui
}
