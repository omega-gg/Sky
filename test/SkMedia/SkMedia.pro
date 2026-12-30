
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

HEADERS += ../SkGui/TestBackend.h

SOURCES += TestBackendSubtitle.cpp \
           TestControllerMedia.cpp \
           TestControllerMediaVbml.cpp

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD -lSkBackendD -lSkMediaD
} else {
    LIBS += -lSkGui -lSkBackend -lSkMedia
}
