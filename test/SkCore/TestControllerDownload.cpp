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
#include <WControllerDownload>
#include <WLoaderNetwork>

// Test includes
#include <Test.h>
#include <TestServer.h>

class TestControllerDownload : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void cleanup();

    void getData   ();
    void parameters();
    void getError  ();

    void redirect     ();
    void redirectNone ();
    void redirectMax  ();
    void redirectText ();

    void timeout();
    void abort  ();

    void takeReply();

    void maxJobs ();
    void priority();
    void maxHost ();
    void delay   ();

    void deleteData  ();
    void deleteLoader();

    void proxy        ();
    void proxyPassword();

private: // Functions
    WRemoteData * get(const QString & path, const WRemoteParameters & parameters
                                                                      = WRemoteParameters());

    bool wait(WRemoteData * data);

private: // Variables
    TestServer * server;

    QObject * parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WRemoteData * TestControllerDownload::get(const QString           & path,
                                          const WRemoteParameters & parameters)
{
    return wControllerDownload->getData(server->url(path), parent,
                                        QNetworkRequest::NormalPriority, parameters);
}

bool TestControllerDownload::wait(WRemoteData * data)
{
    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    return spy.wait();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerDownload::init()
{
    server = new TestServer;
    parent = new QObject;

    server->add("/a", "text");

    server->add("/redirect", "", "Location: /a", "302 Found");
    server->add("/loop",     "", "Location: /loop", "302 Found");
}

void TestControllerDownload::cleanup()
{
    // NOTE: This deletes the requests too.
    delete parent;
    delete server;
}

//-------------------------------------------------------------------------------------------------

void TestControllerDownload::getData()
{
    WRemoteData * data = get("/a");

    QCOMPARE(data->parent(), parent);

    QVERIFY(wait(data));

    QVERIFY(data->hasError() == false);

    QCOMPARE(data->url    (), server->url("/a"));
    QCOMPARE(data->urlBase(), server->url("/a"));

    QCOMPARE(data->host(), QString("127.0.0.1"));

    QCOMPARE(data->priority(), QNetworkRequest::NormalPriority);

    QCOMPARE(data->networkReply(), data->reply());

    QCOMPARE(data->readAll(), QByteArray("text"));

    // NOTE: The controller is the default parent.
    data = wControllerDownload->getData(server->url("/a"));

    QCOMPARE(data->parent(), wControllerDownload);

    delete data;
}

void TestControllerDownload::parameters()
{
    WRemoteParameters parameters;

    parameters.scope = WAbstractLoader::ScopeText;

    parameters.method = "PUT";
    parameters.header = "A: b";
    parameters.body   = "body";

    parameters.redirect = false;
    parameters.cookies  = false;

    parameters.maxHost = 1;
    parameters.delay   = 2;
    parameters.timeout = 3000;

    WRemoteData * data = get("/a", parameters);

    QCOMPARE(data->scope(), WAbstractLoader::ScopeText);

    QCOMPARE(data->method(), QString("PUT"));
    QCOMPARE(data->header(), QString("A: b"));
    QCOMPARE(data->body  (), QString("body"));

    QVERIFY(data->redirect() == false);
    QVERIFY(data->cookies () == false);

    QCOMPARE(data->maxHost(), 1);
    QCOMPARE(data->delay  (), 2);
    QCOMPARE(data->timeout(), 3000);

    QCOMPARE(data->parameters().timeout, 3000);

    QVERIFY(wait(data));
}

void TestControllerDownload::getError()
{
    server->add("/error", "none", "Content-Type: text/plain", "404 Not Found");

    WRemoteData * data = get("/error");

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Get failed .*/error code 203"));

    QVERIFY(wait(data));

    QVERIFY(data->hasError());
    QVERIFY(data->error().isEmpty() == false);

    // NOTE: We can still read the page.
    QCOMPARE(data->readAll(), QByteArray("none"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerDownload::redirect()
{
    WRemoteData * data = get("/redirect");

    QVERIFY(wait(data));

    QVERIFY(data->hasError() == false);

    QCOMPARE(data->url    (), server->url("/a"));
    QCOMPARE(data->urlBase(), server->url("/redirect"));

    QCOMPARE(data->readAll(), QByteArray("text"));
}

void TestControllerDownload::redirectNone()
{
    WRemoteParameters parameters;

    parameters.redirect = false;

    WRemoteData * data = get("/redirect", parameters);

    QVERIFY(wait(data));

    QCOMPARE(data->url(), server->url("/redirect"));

    QCOMPARE(server->requests.count(), 1);
}

void TestControllerDownload::redirectMax()
{
    WLoaderNetwork loader;

    QCOMPARE(loader.maxRedirect(), 16);

    QSignalSpy spy(&loader, SIGNAL(maxRedirectChanged()));

    loader.setMaxRedirect(2);
    loader.setMaxRedirect(2);

    QCOMPARE(spy.count(), 1);

    WRemoteData * data = wControllerDownload->getData(&loader, server->url("/loop"), parent);

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Maximum redirects reached"));

    QVERIFY(wait(data));

    QVERIFY(data->hasError());

    QCOMPARE(server->requests.count(), 3);
}

void TestControllerDownload::redirectText()
{
    WRemoteParameters parameters;

    parameters.scope = WAbstractLoader::ScopeText;

    WRemoteData * data = get("/redirect", parameters);

    QVERIFY(wait(data));

    // FIXME: A redirection without a text type is not followed. That's what youtu.be, github.com
    //        and reddit.com are sending.
    QEXPECT_FAIL("", "The redirection is not followed", Abort);

    QCOMPARE(data->url(), server->url("/a"));

    QCOMPARE(data->readAll(), QByteArray("text"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerDownload::timeout()
{
    // NOTE: The server never replies to this one.
    WRemoteData * data = wControllerDownload->getData(server->url("/none"), 10, parent);

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Get failed .*/none code 5"));

    QVERIFY(wait(data));

    QVERIFY(data->hasError());
}

void TestControllerDownload::abort()
{
    WRemoteData * data = get("/none");

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Get failed .*/none code 5"));

    data->abort();

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->hasError());

    // NOTE: The request is already finished.
    data->abort();

    QCOMPARE(spy.count(), 1);
}

void TestControllerDownload::takeReply()
{
    WRemoteData * data = get("/a");

    QVERIFY(wait(data));

    QObject object;

    QIODevice * reply = data->takeReply(&object);

    QCOMPARE(reply->parent(), &object);

    QVERIFY(data->reply    () == NULL);
    QVERIFY(data->takeReply() == NULL);

    QVERIFY(data->readAll().isEmpty());

    delete data;

    QCOMPARE(reply->readAll(), QByteArray("text"));
}

//-------------------------------------------------------------------------------------------------

void TestControllerDownload::maxJobs()
{
    QCOMPARE(wControllerDownload->maxJobs(), 16);

    QSignalSpy spy(wControllerDownload, SIGNAL(maxJobsChanged()));

    wControllerDownload->setMaxJobs(1);
    wControllerDownload->setMaxJobs(1);

    QCOMPARE(spy.count(), 1);

    WRemoteData * dataA = get("/a");
    WRemoteData * dataB = get("/a");

    QVERIFY(dataA->reply());
    QVERIFY(dataB->reply() == NULL);

    // NOTE: The second one starts when the first one is finished.
    QVERIFY(wait(dataB));

    wControllerDownload->setMaxJobs(16);
}

void TestControllerDownload::priority()
{
    wControllerDownload->setMaxJobs(1);

    WRemoteData * dataA = get("/a");

    WRemoteData * dataB
        = wControllerDownload->getData(server->url("/a"), parent, QNetworkRequest::LowPriority);

    WRemoteData * dataC
        = wControllerDownload->getData(server->url("/a"), parent, QNetworkRequest::HighPriority);

    delete dataA;

    QVERIFY(dataB->reply() == NULL);
    QVERIFY(dataC->reply());

    wControllerDownload->setMaxJobs(16);
}

void TestControllerDownload::maxHost()
{
    WRemoteParameters parameters;

    parameters.maxHost = 1;

    WRemoteData * dataA = get("/none", parameters);
    WRemoteData * dataB = get("/none", parameters);

    WRemoteData * dataC = get("/none");

    QVERIFY(dataA->reply());
    QVERIFY(dataB->reply() == NULL);
    QVERIFY(dataC->reply());

    delete dataA;

    // NOTE: The third one is still running.
    QVERIFY(dataB->reply() == NULL);

    delete dataC;

    QVERIFY(dataB->reply());
}

void TestControllerDownload::delay()
{
    WRemoteParameters parameters;

    parameters.delay = 50;

    WRemoteData * dataA = get("/a", parameters);
    WRemoteData * dataB = get("/a", parameters);

    // NOTE: We only space the requests that ask for it.
    WRemoteData * dataC = get("/a");

    QVERIFY(dataA->reply());
    QVERIFY(dataB->reply() == NULL);
    QVERIFY(dataC->reply());

    QVERIFY(wait(dataB));
}

//-------------------------------------------------------------------------------------------------

void TestControllerDownload::deleteData()
{
    wControllerDownload->setMaxJobs(1);

    WRemoteData * dataA = get("/none");
    WRemoteData * dataB = get("/none");
    WRemoteData * dataC = get("/none");

    delete dataB;

    QVERIFY(dataC->reply() == NULL);

    delete dataA;

    QVERIFY(dataC->reply());

    wControllerDownload->setMaxJobs(16);
}

void TestControllerDownload::deleteLoader()
{
    wControllerDownload->setMaxJobs(1);

    WLoaderNetwork * loader = new WLoaderNetwork;

    WRemoteData * dataA = get("/none");
    WRemoteData * dataB = wControllerDownload->getData(loader, server->url("/a"), parent);

    QVERIFY(dataB->reply() == NULL);

    // NOTE: The pending request goes to the default loader.
    // FIXME: Qt crashes when we delete the loader with a running request. Nothing does it for now.
    delete loader;

    delete dataA;

    QVERIFY(wait(dataB));

    QCOMPARE(dataB->readAll(), QByteArray("text"));

    wControllerDownload->setMaxJobs(16);
}

//-------------------------------------------------------------------------------------------------

void TestControllerDownload::proxy()
{
    wControllerDownload->setProxy("127.0.0.1", server->serverPort());

    WRemoteData * data = wControllerDownload->getData("http://omega.invalid/a", parent);

    QVERIFY(wait(data));

    QCOMPARE(data->readAll(), QByteArray("text"));

    QVERIFY(server->requests.first().startsWith("GET http://omega.invalid/a "));

    wControllerDownload->clearProxy();

    QVERIFY(wait(get("/a")));

    QVERIFY(server->requests.last().startsWith("GET /a "));
}

void TestControllerDownload::proxyPassword()
{
    server->add("/a", "", "Proxy-Authenticate: Basic realm=\"a\"",
                "407 Proxy Authentication Required");

    wControllerDownload->setProxy("127.0.0.1", server->serverPort(), "password");

    WRemoteData * data = wControllerDownload->getData("http://omega.invalid/a", parent);

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression("Get failed .*/a code 105"));

    QVERIFY(wait(data));

    wControllerDownload->clearProxy();

    // NOTE: The password is sent as the user name. Without a user name Qt doesn't send anything.
    QVERIFY(server->requests.last().contains("Basic " + QByteArray("password:").toBase64()));
}

W_TEST(TestControllerDownload)

#include "TestControllerDownload.moc"
