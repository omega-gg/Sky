SK = $$PWD/..

gcov {
    DESTDIR = $$SK/build/coverage
} else {
    DESTDIR = $$SK/build/test
}

QT += testlib

CONFIG += console

macx:CONFIG -= app_bundle

# C++17
CONFIG += c++1z

include($$SK/src/Sk.pri)

INCLUDEPATH += $$PWD \
               $$SK/include/SkCore \
               $$SK/include

HEADERS += $$PWD/Test.h \
           $$PWD/TestServer.h

SOURCES += $$PWD/main.cpp

CONFIG(debug, debug|release) {
    LIBS += -L$$SK/lib -lSkCoreD
} else {
    LIBS += -L$$SK/lib -lSkCore
}
