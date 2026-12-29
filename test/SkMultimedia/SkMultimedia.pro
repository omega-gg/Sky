include(../Test.pri)

TARGET = TestMultimedia

QT += multimedia

INCLUDEPATH += $$SK/include/SkBarcode \
               $$SK/include/SkMultimedia

SOURCES += TestFilterBarcode.cpp

CONFIG(debug, debug|release) {
    LIBS += -lSkBarcodeD -lSkMultimediaD
} else {
    LIBS += -lSkBarcode -lSkMultimedia
}
