include(../Test.pri)

TARGET = TestGui

QT += quick network xml svg widgets

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

# NOTE: This creates a graphical application in main.cpp.
DEFINES += TEST_GUI

INCLUDEPATH += $$SK/include/SkGui \
               $$SK/include/$$QTX \
               $$SK/include/$$QTX/QtCore \
               $$SK/include/$$QTX/QtGui \
               $$SK/include/$$QTX/QtQml \
               $$SK/include/$$QTX/QtQuick

HEADERS += TestBackend.h \
           TestItem.h \
           TestModel.h \
           TestPlayerBackend.h

SOURCES += TestAbstractBackend.cpp \
           TestAbstractHook.cpp \
           TestAccountBackend.cpp \
           TestAccountList.cpp \
           TestAccountPush.cpp \
           TestActionCue.cpp \
           TestBackendNet.cpp \
           TestBookmarkTrack.cpp \
           TestChapter.cpp \
           TestControllerPlaylist.cpp \
           TestControllerPlaylistData.cpp \
           TestControllerPlaylistLoad.cpp \
           TestControllerView.cpp \
           TestDeclarativeAnimated.cpp \
           TestDeclarativeApplication.cpp \
           TestDeclarativeBorderImage.cpp \
           TestDeclarativeContextualPage.cpp \
           TestDeclarativeImage.cpp \
           TestDeclarativeImageScale.cpp \
           TestDeclarativeImageSvg.cpp \
           TestDeclarativeItem.cpp \
           TestDeclarativeListView.cpp \
           TestDeclarativeMouseArea.cpp \
           TestDeclarativeNoise.cpp \
           TestDeclarativePlayer.cpp \
           TestDeclarativeTextSvg.cpp \
           TestHookOutput.cpp \
           TestImageFilter.cpp \
           TestImageFilterColor.cpp \
           TestImageFilterMask.cpp \
           TestInputCue.cpp \
           TestLibraryFolder.cpp \
           TestLoaderAccount.cpp \
           TestLoaderPlaylist.cpp \
           TestLoaderWeb.cpp \
           TestModelCompletionGoogle.cpp \
           TestModelContextual.cpp \
           TestModelLibraryFolder.cpp \
           TestModelList.cpp \
           TestModelOutput.cpp \
           TestModelPlaylist.cpp \
           TestModelRange.cpp \
           TestModelTabs.cpp \
           TestPixmapCache.cpp \
           TestPlayer.cpp \
           TestPlaylist.cpp \
           TestSubtitle.cpp \
           TestTabTrack.cpp \
           TestTabsTrack.cpp \
           TestTrack.cpp \
           TestView.cpp \
           TestViewDrag.cpp \
           TestViewInput.cpp \
           TestViewResizer.cpp \
           TestWindow.cpp

OTHER_FILES += QtWebView/WebView.qml \
               QtWebView/qmldir

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD
} else {
    LIBS += -lSkGui
}
