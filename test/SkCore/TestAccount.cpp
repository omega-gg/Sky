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
#include <WControllerFile>

// Test includes
#include <Test.h>
#include <TestServer.h>

class TestAccount : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void cleanup();

    void properties();

    void login           ();
    void loginCredentials();
    void loginNetwork    ();
    void loginTwice      ();
    void loginForget     ();

    void check     ();
    void checkError();

    void load     ();
    void loadError();

    void logout();

    void request();

private: // Functions
    bool wait();

    QString path() const;

private: // Variables
    TestServer * server;

    WAccount * account;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestAccount::wait()
{
    return QTest::qWaitFor([this]() { return (account->isLoading() == false); });
}

QString TestAccount::path() const
{
    return wControllerFile->pathStorage() + "/account.ini";
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestAccount::init()
{
    server = new TestServer;

    server->add("/token", "{ \"access_token\": \"access\", \"refresh_token\": \"refresh\","
                          "  \"expires_in\": 3600, \"user\": { \"email\": \"a@a.gg\" } }");

    account = new WAccount;

    account->setUrl(server->url(""));
    account->setKey("key");
}

void TestAccount::cleanup()
{
    delete account;
    delete server;

    QFile::remove(path());
}

//-------------------------------------------------------------------------------------------------

void TestAccount::properties()
{
    QSignalSpy spyUrl  (account, SIGNAL(urlChanged     ()));
    QSignalSpy spyKey  (account, SIGNAL(keyChanged     ()));
    QSignalSpy spyCheck(account, SIGNAL(urlCheckChanged()));

    for (int i = 0; i < 2; i++)
    {
        account->setUrl     ("url");
        account->setKey     ("a");
        account->setUrlCheck("check");
    }

    QCOMPARE(account->url     (), QString("url"));
    QCOMPARE(account->key     (), QString("a"));
    QCOMPARE(account->urlCheck(), QString("check"));

    QCOMPARE(spyUrl  .count(), 1);
    QCOMPARE(spyKey  .count(), 1);
    QCOMPARE(spyCheck.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestAccount::login()
{
    QSignalSpy spyEmail    (account, SIGNAL(emailChanged    ()));
    QSignalSpy spyConnected(account, SIGNAL(connectedChanged()));
    QSignalSpy spyLoading  (account, SIGNAL(loadingChanged  ()));

    account->login("a@a.gg", "pass");

    QVERIFY(account->isLoading());

    QVERIFY(wait());

    QVERIFY(account->isConnected());

    QCOMPARE(account->email(), QString("a@a.gg"));
    QCOMPARE(account->error(), WAccount::ErrorNone);

    QCOMPARE(spyEmail    .count(), 1);
    QCOMPARE(spyConnected.count(), 1);
    QCOMPARE(spyLoading  .count(), 2);

    QByteArray request = server->requests.first();

    QVERIFY(request.startsWith("POST /token?grant_type=password "));

    QVERIFY(request.endsWith("{\"email\":\"a@a.gg\",\"password\":\"pass\"}"));

    // NOTE: The token is saved, but we can't read it.
    QByteArray data = WControllerFile::readAll(path());

    QVERIFY(data.contains("token="));

    QVERIFY(data.contains("refresh") == false);
}

void TestAccount::loginCredentials()
{
    server->add("/token", "{}", "Content-Type: application/json", "400 Bad Request");

    QSignalSpy spy(account, SIGNAL(errorChanged()));

    account->login("a@a.gg", "none");

    QVERIFY(wait());

    QVERIFY(account->isConnected() == false);

    QCOMPARE(account->error(), WAccount::ErrorCredentials);

    QCOMPARE(spy.count(), 1);
}

void TestAccount::loginNetwork()
{
    // NOTE: The server closes the connection.
    server->replies.insert("/token", QByteArray());

    account->login("a@a.gg", "pass");

    QVERIFY(wait());

    QVERIFY(account->isConnected() == false);

    QCOMPARE(account->error(), WAccount::ErrorNetwork);
}

void TestAccount::loginTwice()
{
    // NOTE: The second login replaces the first one.
    account->login("b@a.gg", "pass");
    account->login("a@a.gg", "pass");

    QVERIFY(account->isLoading());

    QVERIFY(wait());

    QVERIFY(account->isConnected());

    QCOMPARE(account->error(), WAccount::ErrorNone);
}

void TestAccount::loginForget()
{
    account->login("a@a.gg", "pass", false);

    QVERIFY(wait());

    QVERIFY(account->isConnected());

    QVERIFY(WControllerFile::readAll(path()).contains("token") == false);
}

//-------------------------------------------------------------------------------------------------

void TestAccount::check()
{
    server->add("/check", "[{}]");

    account->setUrlCheck(server->url("/check"));

    account->login("a@a.gg", "pass");

    QVERIFY(wait());

    QVERIFY(account->isConnected());

    QByteArray request = server->requests.last();

    QVERIFY(request.startsWith("GET /check "));

    QVERIFY(request.contains("Bearer access"));
}

void TestAccount::checkError()
{
    server->add("/check", "[]");

    account->setUrlCheck(server->url("/check"));

    account->login("a@a.gg", "pass");

    QVERIFY(wait());

    QVERIFY(account->isConnected() == false);

    QVERIFY(account->email().isEmpty());

    QCOMPARE(account->error(), WAccount::ErrorAccess);

    QVERIFY(WControllerFile::readAll(path()).contains("token") == false);
}

//-------------------------------------------------------------------------------------------------

void TestAccount::load()
{
    // NOTE: Nothing is saved yet.
    account->load();

    QVERIFY(account->isLoading() == false);

    account->login("a@a.gg", "pass");

    QVERIFY(wait());

    delete account;

    account = new WAccount;

    account->setUrl(server->url(""));

    account->load();

    // NOTE: We have the email right away.
    QCOMPARE(account->email(), QString("a@a.gg"));

    QVERIFY(wait());

    QVERIFY(account->isConnected());

    QByteArray request = server->requests.last();

    QVERIFY(request.startsWith("POST /token?grant_type=refresh_token "));

    QVERIFY(request.endsWith("{\"refresh_token\":\"refresh\"}"));
}

void TestAccount::loadError()
{
    account->login("a@a.gg", "pass");

    QVERIFY(wait());

    server->replies.insert("/token", QByteArray());

    account->load();

    QVERIFY(wait());

    QCOMPARE(account->error(), WAccount::ErrorNetwork);

    // NOTE: We keep the session when the server is unreachable.
    QVERIFY(WControllerFile::readAll(path()).contains("token="));

    server->add("/token", "{}", "Content-Type: application/json", "400 Bad Request");

    account->load();

    QVERIFY(wait());

    QCOMPARE(account->error(), WAccount::ErrorCredentials);

    QVERIFY(WControllerFile::readAll(path()).contains("token=") == false);
}

void TestAccount::logout()
{
    account->login("a@a.gg", "pass");

    QVERIFY(wait());

    account->logout();

    QVERIFY(account->isConnected() == false);

    QVERIFY(account->email().isEmpty());

    QVERIFY(WControllerFile::readAll(path()).contains("token=") == false);

    QTRY_COMPARE(server->requests.count(), 2);

    QByteArray request = server->requests.last();

    QVERIFY(request.startsWith("POST /logout?scope=local "));

    QVERIFY(request.contains("Bearer access"));
}

void TestAccount::request()
{
    server->add("/a", "text");

    QNetworkReply * reply = account->get(server->url("/a"));

    QSignalSpy spy(reply, SIGNAL(destroyed()));

    // NOTE: The reply is deleted once finished.
    QVERIFY(spy.wait());

    QByteArray request = server->requests.last().toLower();

    QVERIFY(request.contains("apikey: key"));

    QVERIFY(request.contains("authorization") == false);

    account->post(server->url("/a"), "{}");

    QTRY_COMPARE(server->requests.count(), 2);

    request = server->requests.last().toLower();

    QVERIFY(request.contains("content-type: application/json"));

    QVERIFY(request.endsWith("{}"));
}

W_TEST(TestAccount)

#include "TestAccount.moc"
