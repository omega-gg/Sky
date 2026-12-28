include(../Test.pri)

TARGET = TestCore

QT += qml network xml

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

SOURCES += TestCache.cpp \
           TestControllerApplication.cpp \
           TestControllerFile.cpp \
           TestControllerNetwork.cpp \
           TestControllerXml.cpp \
           TestCrypter.cpp \
           TestFileWatcher.cpp \
           TestListId.cpp \
           TestLocalObject.cpp \
           TestRegExp.cpp \
           TestThreadActions.cpp \
           TestUnzipper.cpp \
           TestYamlReader.cpp \
           TestZipper.cpp
