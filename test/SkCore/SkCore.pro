include(../Test.pri)

TARGET = TestCore

QT += qml network xml

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

SOURCES += TestAccount.cpp \
           TestBashManager.cpp \
           TestBashScript.cpp \
           TestBroadcastClient.cpp \
           TestBroadcastServer.cpp \
           TestCache.cpp \
           TestControllerApplication.cpp \
           TestControllerDeclarative.cpp \
           TestControllerDownload.cpp \
           TestControllerFile.cpp \
           TestControllerNetwork.cpp \
           TestControllerXml.cpp \
           TestCookieJar.cpp \
           TestCrypter.cpp \
           TestFileWatcher.cpp \
           TestListId.cpp \
           TestLoaderNetwork.cpp \
           TestLoaderVbml.cpp \
           TestLocalObject.cpp \
           TestRegExp.cpp \
           TestThreadActions.cpp \
           TestUnzipper.cpp \
           TestYamlReader.cpp \
           TestZipper.cpp
