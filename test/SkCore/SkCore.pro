include(../Test.pri)

TARGET = TestCore

QT += qml network xml

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

SOURCES += TestControllerApplication.cpp \
           TestControllerNetwork.cpp \
           TestControllerXml.cpp \
           TestListId.cpp \
           TestRegExp.cpp \
           TestYamlReader.cpp
