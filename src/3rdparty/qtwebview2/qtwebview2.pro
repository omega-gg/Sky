# NOTE MinGW: Qt builds its WebView2 backend with MSVC only. This is Qt 6.12.1's
#             src/plugins/windows with three edits: qwebview2webview_p.h includes
#             qwebview2mingw_p.h, WebErrorStatusToString uses QStringLiteral instead of the
#             MSVC only L#statusValue, and initialize skips the qrc scheme registration
#             (its WebView2EnvironmentOptions.h requires the MSVC only wrl/implements.h).

SK = $$_PRO_FILE_PWD_/../../..

TARGET = qtwebview_webview2

DESTDIR = $$SK/lib/webview

TEMPLATE = lib

CONFIG += plugin

QT += widgets webview-private

HEADERS += qwebview2webview_p.h \
           qwebview2mingw_p.h \

SOURCES += qwebview2webview.cpp \
           qwebview2webviewplugin.cpp \

OTHER_FILES += windows.json

INCLUDEPATH += $$SK/include/WebView2

LIBS += -L$$SK/lib -lWebView2Loader -lurlmon -lole32
