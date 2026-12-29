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
#include <WAccount>
#include <WControllerDownload>
#include <WControllerPlaylist>
#include <WLoaderAccount>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestLoaderAccount
//-------------------------------------------------------------------------------------------------

class TestLoaderAccount : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void get  ();
    void post ();
    void error();
    void abort();

private: // Variables
    TestServer * _server;

    WAccount * _account;

    WLoaderAccount * _loader;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderAccount::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestLoaderAccount::init()
{
    _server = new TestServer;

    _account = new WAccount;

    _account->setKey("key");

    _loader = new WLoaderAccount(_account);

    wControllerPlaylist->registerLoader(WBackendNetQuery::TypeAccount, _loader);
}

void TestLoaderAccount::cleanup()
{
    wControllerPlaylist->unregisterLoader(WBackendNetQuery::TypeAccount);

    delete _loader;
    delete _account;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestLoaderAccount::get()
{
    _server->add("/a", "text");

    WBackendNetQuery query(WBackendNetQuery::TypeAccount, _server->url("/a"));

    WRemoteData * data = wControllerPlaylist->getData(query, _loader);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QVERIFY(data->hasError() == false);

    QCOMPARE(data->readAll(), QByteArray("text"));

    // NOTE: The account adds its headers.
    QVERIFY(_server->requests.first().startsWith("GET"));

    QVERIFY(_server->requests.first().toLower().contains("apikey: key"));
}

void TestLoaderAccount::post()
{
    _server->add("/a", "text");

    WBackendNetQuery query(WBackendNetQuery::TypeAccount, _server->url("/a"));

    query.body = "{ \"a\": 1 }";

    WRemoteData * data = wControllerPlaylist->getData(query, _loader);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QCOMPARE(data->readAll(), QByteArray("text"));

    QVERIFY(_server->requests.first().startsWith("POST"));

    QVERIFY(_server->requests.first().endsWith("{ \"a\": 1 }"));
}

void TestLoaderAccount::error()
{
    _server->add("/a", "", "Content-Type: text/plain", "404 Not Found");

    WBackendNetQuery query(WBackendNetQuery::TypeAccount, _server->url("/a"));

    WRemoteData * data = wControllerPlaylist->getData(query, _loader);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QVERIFY(data->hasError());

    QVERIFY(data->readAll().isEmpty());
}

void TestLoaderAccount::abort()
{
    WBackendNetQuery query(WBackendNetQuery::TypeAccount, _server->url("/a"));

    WRemoteData * data = wControllerPlaylist->getData(query, _loader);

    QTRY_COMPARE(_server->requests.count(), 1);

    delete data;

    // NOTE: The reply is ignored.
    _server->add("/a", "text");

    QTest::qWait(10);

    // NOTE: The loader still works.
    data = wControllerPlaylist->getData(query, _loader);

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QVERIFY(spy.wait());

    QCOMPARE(data->readAll(), QByteArray("text"));
}

W_TEST(TestLoaderAccount)

#include "TestLoaderAccount.moc"
