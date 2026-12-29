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
#include <WAccountList>
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include "TestBackend.h"

//-------------------------------------------------------------------------------------------------
// TestAccountList
//-------------------------------------------------------------------------------------------------

class TestAccountList : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void load      ();
    void addAccount();

    void removeTracks       ();
    void removeTracksInvalid();

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    WAccountList * _list;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestAccountList::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestAccountList::init()
{
    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));

    _list = new WAccountList;
}

void TestAccountList::cleanup()
{
    delete _list;
    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestAccountList::load()
{
    QSignalSpy spy(_list, SIGNAL(accountsChanged()));

    // NOTE: Only the 'test' backend has an account.
    _list->load(QStringList() << "search" << "test" << "none");

    QVERIFY(_list->accounts().isEmpty());

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_list->accounts().count(), 1);

    QVariantMap account = _list->accounts().first().toMap();

    QCOMPARE(account.value("id")   .toString(), QString("test"));
    QCOMPARE(account.value("title").toString(), QString("TEST"));
    QCOMPARE(account.value("cover").toString(), QString("cover"));

    QObject * object = account.value("account").value<QObject *>();

    QVERIFY(qobject_cast<WAccountBackend *> (object));

    // NOTE: The feeds come first.
    QVariantList playlists = account.value("playlists").toList();

    QCOMPARE(playlists.count(), 2);

    QVariantMap playlist = playlists.first().toMap();

    QCOMPARE(playlist.value("title") .toString(), QString("Feed"));
    QCOMPARE(playlist.value("source").toString(),
             WControllerPlaylist::createSource("test", "view", "feed"));

    QVERIFY(playlist.value("feed").toBool());

    playlist = playlists.last().toMap();

    QCOMPARE(playlist.value("title").toString(), QString("List"));

    QVERIFY(playlist.value("feed").toBool() == false);

    // NOTE: We keep the same account.
    _list->load(QStringList() << "test");

    QTRY_COMPARE(spy.count(), 2);

    QCOMPARE(_list->accounts().count(), 1);

    QCOMPARE(_list->accounts().first().toMap().value("account").value<QObject *>(), object);
}

void TestAccountList::addAccount()
{
    QObject object;

    // NOTE: This one has no backend.
    _list->addAccount("app", &object);

    QSignalSpy spy(_list, SIGNAL(accountsChanged()));

    _list->load(QStringList() << "test" << "app");

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_list->accounts().count(), 2);

    QVariantMap account = _list->accounts().first().toMap();

    QCOMPARE(account.value("id")   .toString(), QString("app"));
    QCOMPARE(account.value("title").toString(), QString("app"));

    QCOMPARE(account.value("account").value<QObject *>(), &object);

    QVERIFY(account.value("playlists").toList().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestAccountList::removeTracks()
{
    _list->load(QStringList() << "test");

    QTRY_COMPARE(_list->accounts().count(), 1);

    WPlaylist playlist;

    playlist.applySource(WControllerPlaylist::createSource("test", "view", "list"));

    playlist.addSources("a\nb\nc#t=10");

    QVERIFY(_list->canRemove(&playlist));

    _server->add("/remove/list/[\"a\",\"c\"]", "");

    _list->removeTracks(&playlist, QVariantList() << 0 << 2);

    QTRY_COMPARE(_server->requests.count(), 1);

    QVERIFY(QByteArray::fromPercentEncoding(_server->requests.first())
            .contains("/remove/list/[\"a\",\"c\"]"));

    // NOTE: Only the server removes the tracks.
    QCOMPARE(playlist.count(), 3);
}

void TestAccountList::removeTracksInvalid()
{
    WPlaylist playlist;

    playlist.addSources("a");

    // NOTE: The account is not in the list.
    playlist.applySource(WControllerPlaylist::createSource("test", "view", "list"));

    QVERIFY(_list->canRemove(&playlist) == false);
    QVERIFY(_list->canRemove(NULL)      == false);

    _list->removeTracks(&playlist, QVariantList() << 0);
    _list->removeTracks(NULL,      QVariantList() << 0);

    QObject object;

    _list->addAccount("app", &object);

    // NOTE: This one has no backend.
    playlist.applySource(WControllerPlaylist::createSource("app", "view", "list"));

    QVERIFY(_list->canRemove(&playlist) == false);

    QTest::qWait(10);

    QVERIFY(_server->requests.isEmpty());
}

W_TEST(TestAccountList)

#include "TestAccountList.moc"
