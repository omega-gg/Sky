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
#include <WAccountBackend>
#include <WControllerDownload>
#include <WControllerFile>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include "TestBackend.h"

//-------------------------------------------------------------------------------------------------
// TestAccountBackend
//-------------------------------------------------------------------------------------------------

class TestAccountBackend : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create ();
    void unknown();

    void login       ();
    void loginCode   ();
    void loginError  ();
    void loginTwice  ();
    void loginForget ();
    void loginNetwork();

    void load      ();
    void loadClosed();
    void refresh   ();

    void logout();

private: // Functions
    bool wait();

    QString path() const;

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    WAccountBackend * _account;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestAccountBackend::wait()
{
    return QTest::qWaitFor([this]() { return (_account->isLoading() == false); });
}

QString TestAccountBackend::path() const
{
    return wControllerFile->pathStorage() + "/account-test.ini";
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestAccountBackend::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestAccountBackend::init()
{
    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));

    _server->add("/login//",   "name: a");
    _server->add("/refresh//", "name: b");
    _server->add("/logout//",  "");

    _account = new WAccountBackend("test");
}

void TestAccountBackend::cleanup()
{
    delete _account;
    delete _loader;
    delete _server;

    QFile::remove(path());
}

//-------------------------------------------------------------------------------------------------

void TestAccountBackend::create()
{
    QVERIFY(_account->isConnected() == false);
    QVERIFY(_account->isLoading  () == false);

    QVERIFY(_account->code ().isEmpty());
    QVERIFY(_account->link ().isEmpty());
    QVERIFY(_account->name ().isEmpty());
    QVERIFY(_account->error().isEmpty());

    // NOTE: This does nothing without a session.
    _account->load();

    QVERIFY(_account->isLoading() == false);
}

void TestAccountBackend::unknown()
{
    WAccountBackend account("none");

    account.load  ();
    account.login ();
    account.logout();

    QVERIFY(account.isLoading() == false);

    // NOTE: This backend has no login.
    WAccountBackend accountB("search");

    accountB.login ();
    accountB.logout();

    QVERIFY(accountB.isLoading  () == false);
    QVERIFY(accountB.isConnected() == false);

    QVERIFY(_server->requests.isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestAccountBackend::login()
{
    QSignalSpy spy       (_account, SIGNAL(accountChanged()));
    QSignalSpy spyLoading(_account, SIGNAL(loadingChanged()));

    _account->login();

    QVERIFY(_account->isLoading());

    QVERIFY(wait());

    QVERIFY(_account->isConnected());

    QCOMPARE(_account->name(), QString("a"));

    QCOMPARE(spy       .count(), 1);
    QCOMPARE(spyLoading.count(), 2);

    // NOTE: The backend gets the session.
    QCOMPARE(_loader->get("test")->calls, QStringList() << "account a");

    // NOTE: The session is not readable.
    QByteArray data = WControllerFile::readFile(path());

    QVERIFY(data.isEmpty() == false);

    QVERIFY(data.contains("name") == false);
}

void TestAccountBackend::loginCode()
{
    // NOTE: The user has to enter a code, then the next query waits for the session.
    _server->add("/login//", "code: 1234\nlink: http://a.gg\nnext: refresh");

    _server->replies.remove("/refresh//");

    _account->login();

    QTRY_COMPARE(_account->code(), QString("1234"));

    QCOMPARE(_account->link(), QString("http://a.gg"));

    QVERIFY(_account->isLoading());

    QVERIFY(_account->isConnected() == false);

    _server->add("/refresh//", "name: b");

    QVERIFY(wait());

    QVERIFY(_account->isConnected());

    QVERIFY(_account->code().isEmpty());

    QCOMPARE(_account->name(), QString("b"));
}

void TestAccountBackend::loginError()
{
    _server->add("/login//", "error: invalid");

    QSignalSpy spy(_account, SIGNAL(errorChanged()));

    _account->login();

    QVERIFY(wait());

    QCOMPARE(_account->error(), QString("invalid"));

    QVERIFY(_account->isConnected() == false);

    _server->add("/login//", "name: a");

    _account->login();

    QVERIFY(_account->error().isEmpty());

    QCOMPARE(spy.count(), 2);

    QVERIFY(wait());

    QVERIFY(_account->isConnected());
}

void TestAccountBackend::loginTwice()
{
    _server->replies.remove("/login//");

    _account->login();

    QTRY_COMPARE(_server->requests.count(), 1);

    QSignalSpy spy(_account, SIGNAL(accountChanged()));

    // NOTE: This cancels the first one.
    _account->login();

    QTRY_COMPARE(_server->requests.count(), 2);

    _server->add("/login//", "name: a");

    QVERIFY(wait());

    QCOMPARE(spy.count(), 1);

    QVERIFY(_account->isConnected());
}

void TestAccountBackend::loginForget()
{
    _account->login(false);

    QVERIFY(wait());

    QVERIFY(_account->isConnected());

    WAccountBackend account("test");

    account.load();

    QVERIFY(account.isConnected() == false);
}

void TestAccountBackend::loginNetwork()
{
    _account->login();

    QVERIFY(wait());

    // NOTE: An empty reply closes the connection. We keep the session.
    _server->replies.insert("/login//", QByteArray());

    _account->login();

    QVERIFY(wait());

    QVERIFY(_account->isConnected());

    QCOMPARE(_account->name(), QString("a"));
}

//-------------------------------------------------------------------------------------------------

void TestAccountBackend::load()
{
    _account->login();

    QVERIFY(wait());

    delete _account;

    _account = new WAccountBackend("test");

    // NOTE: The saved session is used right away and refreshed.
    _account->load();

    QVERIFY(_account->isConnected());
    QVERIFY(_account->isLoading  ());

    QCOMPARE(_account->name(), QString("a"));

    QVERIFY(wait());

    QCOMPARE(_account->name(), QString("b"));
}

void TestAccountBackend::loadClosed()
{
    _account->login();

    QVERIFY(wait());

    // NOTE: The session was closed by the server.
    _server->add("/refresh//", "error: closed");

    WAccountBackend account("test");

    account.load();

    QTRY_VERIFY(account.isLoading() == false);

    QVERIFY(account.isConnected() == false);

    QCOMPARE(account.error(), QString("closed"));

    WAccountBackend accountB("test");

    accountB.load();

    QVERIFY(accountB.isConnected() == false);
}

void TestAccountBackend::refresh()
{
    _server->add("/login//", "name: a\nexpiry");

    _account->login();

    QVERIFY(wait());

    // NOTE: The timer waits for a minute at least.
    QVERIFY(QMetaObject::invokeMethod(_account, "onRefresh"));

    QVERIFY(wait());

    QCOMPARE(_account->name(), QString("b"));
}

//-------------------------------------------------------------------------------------------------

void TestAccountBackend::logout()
{
    _account->login();

    QVERIFY(wait());

    _account->logout();

    // NOTE: We don't wait for the reply.
    QVERIFY(_account->isConnected() == false);
    QVERIFY(_account->isLoading  () == false);

    QVERIFY(_account->name().isEmpty());

    QTRY_COMPARE(_server->requests.count(), 2);

    QVERIFY(_server->requests.last().contains("/logout//"));

    WAccountBackend account("test");

    account.load();

    QVERIFY(account.isConnected() == false);

    // NOTE: This cancels the login.
    _account->login ();
    _account->logout();

    QVERIFY(_account->isLoading() == false);

    QTRY_VERIFY(_server->requests.last().contains("/logout//"));

    QTest::qWait(10);

    QVERIFY(_account->isConnected() == false);
}

W_TEST(TestAccountBackend)

#include "TestAccountBackend.moc"
