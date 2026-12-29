include(../Test.pri)

TARGET = TestBarcode

QT += quick network xml svg widgets

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

# NOTE: This creates a graphical application in main.cpp.
DEFINES += TEST_GUI

INCLUDEPATH += ../SkGui \
               $$SK/include/SkGui \
               $$SK/include/SkBarcode \
               $$SK/include/$$QTX \
               $$SK/include/$$QTX/QtCore \
               $$SK/include/$$QTX/QtGui \
               $$SK/include/$$QTX/QtQml \
               $$SK/include/$$QTX/QtQuick

HEADERS += ../SkGui/TestItem.h \
           ../SkGui/TestPlayerBackend.h

SOURCES += TestBarcodeReader.cpp \
           TestBarcodeWriter.cpp \
           TestDeclarativeBarcode.cpp \
           TestDeclarativeScanner.cpp \
           TestDeclarativeScannerHover.cpp \
           TestHookOutputBarcode.cpp \
           TestLoaderBarcode.cpp

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD -lSkBarcodeD
} else {
    LIBS += -lSkGui -lSkBarcode
}
