include(../Test.pri)

TARGET = TestQml

QT += quick network xml svg widgets core5compat multimedia

# NOTE: This creates a graphical application in main.cpp.
DEFINES += TEST_GUI

INCLUDEPATH += $$SK/include/SkGui \
               $$SK/include/SkBackend \
               $$SK/include/SkBarcode \
               $$SK/include/SkMedia \
               $$SK/include/$$QTX \
               $$SK/include/$$QTX/QtCore \
               $$SK/include/$$QTX/QtGui \
               $$SK/include/$$QTX/QtQml \
               $$SK/include/$$QTX/QtQuick

HEADERS += TestQml.h

SOURCES += TestBaseLineEdit.cpp \
           TestLoad.cpp \
           TestPerformance.cpp \
           TestQml.cpp \
           TestScrollList.cpp

OTHER_FILES += components/Main.qml \
               touch/Main.qml

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD -lSkBackendD -lSkBarcodeD -lSkMediaD
} else {
    LIBS += -lSkGui -lSkBackend -lSkBarcode -lSkMedia
}
