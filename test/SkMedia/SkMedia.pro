
include(../Test.pri)

TARGET = TestMedia

QT += quick network xml svg widgets

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

# NOTE: This creates a graphical application in main.cpp.
DEFINES += TEST_GUI

INCLUDEPATH += ../SkGui \
               $$SK/include/SkGui \
               $$SK/include/SkBackend \
               $$SK/include/SkMedia \
               $$SK/include/$$QTX \
               $$SK/include/$$QTX/QtCore \
               $$SK/include/$$QTX/QtGui \
               $$SK/include/$$QTX/QtQml \
               $$SK/include/$$QTX/QtQuick

HEADERS += ../SkGui/TestBackend.h \
           TestVideo.h \
           TestWave.h

SOURCES += TestBackendFfmpeg.cpp \
           TestBackendManager.cpp \
           TestBackendSubtitle.cpp \
           TestBackendVlc.cpp \
           TestBackendYuv.cpp \
           TestChromecast.cpp \
           TestChromecastScanner.cpp \
           TestControllerMedia.cpp \
           TestControllerMediaVbml.cpp \
           TestFfmpegDownload.cpp \
           TestFfmpegEncoder.cpp \
           TestFfmpegGraph.cpp \
           TestFfmpegPlayer.cpp \
           TestFfmpegRelay.cpp \
           TestMediaDownload.cpp

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD -lSkBackendD -lSkMediaD
} else {
    LIBS += -lSkGui -lSkBackend -lSkMedia
}

# NOTE: We need FFmpeg to generate the videos that we test.
!contains(DEFINES, SK_VLC) {
    QT += multimedia

    INCLUDEPATH += $$SK/include/ffmpeg

    LIBS += -lsk-avformat \
            -lsk-avcodec \
            -lsk-avutil
}
