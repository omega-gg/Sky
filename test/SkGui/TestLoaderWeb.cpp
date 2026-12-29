//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of the tests for Sky kit.

    - GNU Lesser General Public License Usage:
    This file may be used under the terms of the GNU Lesser General Public License version 3 as
    published by the Free Software Foundation and appearing in the LICENSE.md file included in the
    packaging of this file. Please review the following information to ensure the GNU Lesser
    General Public License requirements will be met: https://www.gnu.org/licenses/lgpl.html.

    - Private License Usage:
    Sky kit licensees holding valid private licenses may use this file in accordance with the
    private license agreement provided with the Software or, alternatively, in accordance with the
    terms contained in written agreement between you and Sky kit authors. For further information
    contact us at contact@omega.gg.
*/
//=================================================================================================

// Sk includes
#include <WControllerDeclarative>
#include <WControllerDownload>
#include <WLoaderWeb>

// Test includes
#include <Test.h>

#ifndef SK_NO_LOADERWEB

// Qt includes
#include <QQmlEngine>

//-------------------------------------------------------------------------------------------------
// TestLoaderWeb
//-------------------------------------------------------------------------------------------------

class TestLoaderWeb : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void get      ();
    void challenge();
    void origin   ();
    void retry    ();

    void script_data();
    void script     ();

    void error_data();
    void error     ();

    void abort  ();
    void timeout();

private: // Functions
    WRemoteData * load(const QString           & url,
                       const WRemoteParameters & parameters = WRemoteParameters());

    void loadPage(int status = 2);

    void answer(const QVariant & value);

    // NOTE: This passes the checks of the site.
    void pass();

    QObject * view() const;

    QString url() const;

private: // Variables
    WLoaderWeb * _loader;

    // NOTE: The parent of our queries.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WRemoteData * TestLoaderWeb::load(const QString & url, const WRemoteParameters & parameters)
{
    return wControllerDownload->getData(_loader, url, _parent, QNetworkRequest::NormalPriority,
                                        parameters);
}

void TestLoaderWeb::loadPage(int status)
{
    QMetaObject::invokeMethod(view(), "load", Q_ARG(QVariant, status));
}

void TestLoaderWeb::answer(const QVariant & value)
{
    QMetaObject::invokeMethod(view(), "answer", Q_ARG(QVariant, value));
}

void TestLoaderWeb::pass()
{
    loadPage();

    answer(false);

    loadPage();
}

QObject * TestLoaderWeb::view() const
{
    foreach (QObject * object, _loader->children())
    {
        if (object->property("script").isValid()) return object;
    }

    return NULL;
}

QString TestLoaderWeb::url() const
{
    return view()->property("url").toString();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderWeb::initTestCase()
{
    // NOTE: We replace the WebView of Qt by the one in the test folder.
    QString path = QFileInfo(QFINDTESTDATA("QtWebView/qmldir")).path();

    wControllerDeclarative->engine()->addImportPath(QFileInfo(path).path());
}

void TestLoaderWeb::init()
{
    _loader = new WLoaderWeb;
    _parent = new QObject;
}

void TestLoaderWeb::cleanup()
{
    delete _parent;
    delete _loader;
}

//-------------------------------------------------------------------------------------------------

void TestLoaderWeb::get()
{
    WRemoteData * data = load("https://a.gg/b?c=d#e");

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_VERIFY(view());

    QCOMPARE(view()->property("visible").toBool(), false);

    QCOMPARE(url(), QString("https://a.gg/b?c=d#e"));

    // NOTE: The page is only starting.
    loadPage(0);

    QVERIFY(view()->property("script").toString().isEmpty());

    loadPage();

    QVERIFY(view()->property("script").toString().contains("anubis_challenge"));

    answer(false);

    QCOMPARE(url(), QString("https://a.gg/robots.txt"));

    // NOTE: A failed page is fine, we only need the origin.
    loadPage(3);

    QVERIFY(view()->property("script").toString().contains("XMLHttpRequest"));

    QCOMPARE(spy.count(), 0);

    answer(QString::fromUtf8("200 https://a.gg/f héllo world"));

    QCOMPARE(spy.count(), 1);

    QCOMPARE(data->hasError(), false);

    QCOMPARE(data->url(), QString("https://a.gg/f"));

    QCOMPARE(data->readAll(), QByteArray("héllo world"));
}

void TestLoaderWeb::challenge()
{
    WRemoteData * data = load("https://a.gg/b");

    QTRY_VERIFY(view());

    loadPage();

    answer(true);

    // NOTE: We wait for the page to load again.
    QCOMPARE(url(), QString("https://a.gg/b"));

    pass();

    answer("200 https://a.gg/b text");

    QCOMPARE(data->readAll(), QByteArray("text"));
}

void TestLoaderWeb::origin()
{
    WRemoteData * dataA = load("https://a.gg/a");
    WRemoteData * dataB = load("https://a.gg/b");
    WRemoteData * dataC = load("https://b.gg/c");

    QTRY_VERIFY(view());

    // NOTE: The queries run one after the other.
    pass();

    answer("200 https://a.gg/a a");

    QCOMPARE(dataA->readAll(), QByteArray("a"));

    // NOTE: The second one skips the page.
    QCOMPARE(url(), QString("https://a.gg/robots.txt"));

    QVERIFY(view()->property("script").toString().contains("https://a.gg/b"));

    answer("200 https://a.gg/b b");

    QCOMPARE(dataB->readAll(), QByteArray("b"));

    QCOMPARE(url(), QString("https://b.gg/c"));

    pass();

    answer("200 https://b.gg/c c");

    QCOMPARE(dataC->readAll(), QByteArray("c"));
}

void TestLoaderWeb::retry()
{
    WRemoteData * data = load("https://a.gg/b");

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_VERIFY(view());

    pass();

    answer("403 https://a.gg/b denied");

    // NOTE: We pass the checks again, once.
    QCOMPARE(spy.count(), 0);

    QCOMPARE(url(), QString("https://a.gg/b"));

    pass();

    answer("403 https://a.gg/b denied");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(data->error(), QString("HTTP 403"));
}

//-------------------------------------------------------------------------------------------------

void TestLoaderWeb::script_data()
{
    QTest::addColumn<QString>("method");
    QTest::addColumn<QString>("header");
    QTest::addColumn<QString>("body");

    QTest::addColumn<QString>("result");

    QTest::newRow("get")  << "" << "" << ""
                          << "{\"headers\":{},\"method\":\"GET\",\"url\":\"https://a.gg/b\"}";

    QTest::newRow("post") << "" << "" << "c"
                          << "{\"body\":\"c\",\"headers\":{},\"method\":\"POST\","
                             "\"url\":\"https://a.gg/b\"}";

    QTest::newRow("method") << "PUT" << "" << "\"c\""
                            << "{\"body\":\"\\\"c\\\"\",\"headers\":{},\"method\":\"PUT\","
                               "\"url\":\"https://a.gg/b\"}";

    QTest::newRow("header") << "" << "A: b:c\nnone\nD:e" << ""
                            << "{\"headers\":{\"A\":\"b:c\",\"D\":\"e\"},\"method\":\"GET\","
                               "\"url\":\"https://a.gg/b\"}";
}

void TestLoaderWeb::script()
{
    QFETCH(QString, method);
    QFETCH(QString, header);
    QFETCH(QString, body);

    QFETCH(QString, result);

    WRemoteParameters parameters;

    parameters.method = method;
    parameters.header = header;
    parameters.body   = body;

    load("https://a.gg/b", parameters);

    QTRY_VERIFY(view());

    pass();

    QString script = view()->property("script").toString();

    QVERIFY2(script.endsWith('(' + result + ')'), script.toUtf8().constData());

    answer("200 https://a.gg/b ");
}

//-------------------------------------------------------------------------------------------------

void TestLoaderWeb::error_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("error");
    QTest::addColumn<QByteArray>("content");

    QTest::newRow("404")    << "404 https://a.gg/b a"     << "HTTP 404"       << QByteArray("a");
    QTest::newRow("script") << "0 https://a.gg/b failure" << "failure"        << QByteArray();
    QTest::newRow("empty")  << ""                         << "Request failed" << QByteArray();
}

void TestLoaderWeb::error()
{
    QFETCH(QString, text);
    QFETCH(QString, error);
    QFETCH(QByteArray, content);

    WRemoteData * data = load("https://a.gg/b");

    QTRY_VERIFY(view());

    pass();

    answer(text);

    QCOMPARE(data->error(), error);

    QCOMPARE(data->readAll(), content);
}

//-------------------------------------------------------------------------------------------------

void TestLoaderWeb::abort()
{
    WRemoteData * dataA = load("https://a.gg/a");
    WRemoteData * dataB = load("https://a.gg/b");
    WRemoteData * dataC = load("https://a.gg/c");

    QTRY_VERIFY(view());

    // NOTE: This one is waiting.
    delete dataB;

    pass();

    QVERIFY(view()->property("script").toString().contains("https://a.gg/a"));

    QVariant callback = view()->property("callback");

    // NOTE: This one is running, we go on with the last one.
    delete dataA;

    QVERIFY(view()->property("script").toString().contains("https://a.gg/c"));

    QVariant callbackC = view()->property("callback");

    QSignalSpy spy(dataC, SIGNAL(loaded(WRemoteData *)));

    // NOTE: The former script answers late, we skip it.
    view()->setProperty("callback", callback);

    answer("200 https://a.gg/a a");

    QCOMPARE(spy.count(), 0);

    view()->setProperty("callback", callbackC);

    answer("200 https://a.gg/c c");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(dataC->readAll(), QByteArray("c"));
}

void TestLoaderWeb::timeout()
{
    WRemoteData * dataA = load("https://a.gg/a");
    WRemoteData * dataB = load("https://a.gg/b");

    QTRY_VERIFY(view());

    // NOTE: We don't wait for the timer, it takes 30 seconds.
    QMetaObject::invokeMethod(_loader, "onTimeout");

    QCOMPARE(dataA->error(), QString("Timeout"));

    // NOTE: The next query starts from the page.
    QCOMPARE(url(), QString("https://a.gg/b"));

    pass();

    answer("200 https://a.gg/b b");

    QCOMPARE(dataB->hasError(), false);

    // NOTE: The view is deleted when we're idle.
    QMetaObject::invokeMethod(_loader, "onTimeout");

    QVERIFY(view() == NULL);

    WRemoteData * dataC = load("https://a.gg/c");

    QTRY_VERIFY(view());

    pass();

    answer("200 https://a.gg/c c");

    QCOMPARE(dataC->readAll(), QByteArray("c"));
}

W_TEST(TestLoaderWeb)

#include "TestLoaderWeb.moc"

#endif // SK_NO_LOADERWEB
