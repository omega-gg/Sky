include(../Test.pri)

TARGET = TestBackend

QT += quick network xml svg widgets

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

INCLUDEPATH += $$SK/include/SkGui \
               $$SK/include/SkBackend

SOURCES += TestBackendCache.cpp \
           TestBackendIndex.cpp \
           TestBackendScript.cpp \
           TestBackendUniversal.cpp

OTHER_FILES += backend.vbml

CONFIG(debug, debug|release) {
    LIBS += -lSkGuiD -lSkBackendD
} else {
    LIBS += -lSkGui -lSkBackend
}
