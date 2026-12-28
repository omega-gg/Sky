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

// Qt includes
#include <QNetworkCookieJar>
#include <QNetworkDiskCache>

// Sk includes
#include <WControllerDownload>
#include <WLoaderNetwork>

// Test includes
#include <Test.h>
#include <TestServer.h>

class TestLoaderNetwork : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init();

    void cleanup();

    void cleanupTestCase();

    void request_data();
    void request     ();

    void cookies();

    void scopeText_data();
    void scopeText     ();

    void cache    ();
    void cookieJar();

private: // Functions
    WRemoteData * get(const QString & path, const WRemoteParameters & parameters);

private: // Variables
    TestServer * server;

    WLoaderNetwork * loader;

    WRemoteData * data;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WRemoteData * TestLoaderNetwork::get(const QString           & path,
                                     const WRemoteParameters & parameters)
{
    delete data;

    data = wControllerDownload->getData(loader, server->url(path), NULL,
                                        QNetworkRequest::NormalPriority, parameters);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    spy.wait();

    return data;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderNetwork::initTestCase()
{
    server = new TestServer;

    server->add("/a", "text");
}

void TestLoaderNetwork::init()
{
    server->requests.clear();

    loader = new WLoaderNetwork;

    data = NULL;
}

void TestLoaderNetwork::cleanup()
{
    delete data;
    delete loader;
}

void TestLoaderNetwork::cleanupTestCase()
{
    delete server;
}

//-------------------------------------------------------------------------------------------------

void TestLoaderNetwork::request_data()
{
    QTest::addColumn<QString>("method");
    QTest::addColumn<QString>("header");
    QTest::addColumn<QString>("body");

    QTest::addColumn<QByteArray>("line");
    QTest::addColumn<QByteArray>("content");

    QString agent = "user-agent: mozilla/5.0 applewebkit/537 chrome/90 safari/537";

    QTest::newRow("get")  << "" << QString() << "" << QByteArray("GET /a ") << agent.toUtf8();

    QTest::newRow("post") << "" << QString() << "héé" << QByteArray("POST /a ")
                          << QByteArray("content-length: 5");

    QTest::newRow("method") << "HEAD" << QString() << "" << QByteArray("HEAD /a ")
                            << agent.toUtf8();

    QTest::newRow("method body") << "PUT" << QString() << "a" << QByteArray("PUT /a ")
                                 << QByteArray("content-length: 1");

    // NOTE: An empty header skips the method and the body.
    QTest::newRow("empty") << "PUT" << "" << "a" << QByteArray("GET /a ") << agent.toUtf8();

    QTest::newRow("header") << "" << "A:b\nnone\nUser-Agent: c:d" << "" << QByteArray("GET /a ")
                            << QByteArray("a: b\nuser-agent: c:d");

    QTest::newRow("quotes") << "" << "\"A\" \"b\" \"User-Agent\" \"c\"" << ""
                            << QByteArray("GET /a ") << QByteArray("a: b\nuser-agent: c");
}

void TestLoaderNetwork::request()
{
    QFETCH(QString, method);
    QFETCH(QString, header);
    QFETCH(QString, body);

    QFETCH(QByteArray, line);
    QFETCH(QByteArray, content);

    WRemoteParameters parameters;

    parameters.method = method;
    parameters.header = header;
    parameters.body   = body;

    QVERIFY(get("/a", parameters)->hasError() == false);

    QCOMPARE(server->requests.count(), 1);

    QByteArray request = server->requests.first();

    QVERIFY(request.startsWith(line));

    QList<QByteArray> lines = request.toLower().replace("\r\n", "\n").split('\n');

    foreach (const QByteArray & string, content.split('\n'))
    {
        QVERIFY2(lines.contains(string), request.constData());
    }

    if (line.startsWith("P")) QVERIFY(request.endsWith("\r\n\r\n" + body.toUtf8()));
}

void TestLoaderNetwork::cookies()
{
    server->add("/cookie", "", "Set-Cookie: a=b");

    WRemoteParameters parameters;

    parameters.cookies = false;

    get("/cookie", parameters);
    get("/a",      WRemoteParameters());

    // NOTE: The first request didn't save the cookie.
    QVERIFY(server->requests.last().contains("a=b") == false);

    get("/cookie", WRemoteParameters());
    get("/a",      WRemoteParameters());

    QVERIFY(server->requests.last().contains("a=b"));

    get("/a", parameters);

    QVERIFY(server->requests.last().contains("a=b") == false);
}

//-------------------------------------------------------------------------------------------------

void TestLoaderNetwork::scopeText_data()
{
    QTest::addColumn<QByteArray>("type");
    QTest::addColumn<bool>("complete");

    QTest::newRow("plain") << QByteArray("text/plain")               << true;
    QTest::newRow("html")  << QByteArray("Text/HTML; charset=utf-8") << true;
    QTest::newRow("video") << QByteArray("video/mp4")                << false;
}

void TestLoaderNetwork::scopeText()
{
    QFETCH(QByteArray, type);
    QFETCH(bool, complete);

    server->add("/type", "text", "Content-Type: " + type);

    WRemoteParameters parameters;

    parameters.scope = WAbstractLoader::ScopeText;

    get("/type", parameters);

    QVERIFY(data->hasError() == false);

    QCOMPARE(data->networkReply()->header(QNetworkRequest::ContentTypeHeader).toByteArray(), type);

    // NOTE: We only get the header when it's not a text.
    QCOMPARE(data->reply()->isOpen(), complete);

    if (complete) QCOMPARE(data->readAll(), QByteArray("text"));
}

//-------------------------------------------------------------------------------------------------

void TestLoaderNetwork::cache()
{
    QVERIFY(loader->cache() == NULL);

    QSignalSpy spy(loader, SIGNAL(cacheChanged()));

    QNetworkDiskCache * cache = new QNetworkDiskCache;

    loader->setCache(cache);
    loader->setCache(cache);

    QCOMPARE(loader->cache(), cache);

    QCOMPARE(spy.count(), 1);
}

void TestLoaderNetwork::cookieJar()
{
    QSignalSpy spy(loader, SIGNAL(cookieJarChanged()));

    QNetworkCookieJar * cookieJar = new QNetworkCookieJar;

    loader->setCookieJar(cookieJar);
    loader->setCookieJar(cookieJar);

    QCOMPARE(loader->cookieJar(), cookieJar);

    QCOMPARE(spy.count(), 1);
}

W_TEST(TestLoaderNetwork)

#include "TestLoaderNetwork.moc"
