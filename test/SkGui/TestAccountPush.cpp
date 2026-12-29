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
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>

// Sk includes
#include <WAccount>
#include <WAccountPush>
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestAccountPush
//-------------------------------------------------------------------------------------------------

class TestAccountPush : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void device     ();
    void deviceError();
    void deviceOld  ();

    void push     ();
    void pushTimer();

    void remove    ();
    void removeFull();

    void playlistDestroyed();

private: // Functions
    void create();

    // NOTE: The updates are sent after a second, we don't wait for it.
    void pushNow();

    QJsonObject body(int index) const;

    QString path() const;

private: // Variables
    TestServer * _server;

    WAccount * _account;

    WPlaylist * _playlist;

    WAccountPush * _push;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestAccountPush::create()
{
    _push = new WAccountPush(_account, _playlist, "app",
                             _server->url("/device"), _server->url("/push"),
                             _server->url("/remove"));
}

void TestAccountPush::pushNow()
{
    QMetaObject::invokeMethod(_push, "onPush");
}

QJsonObject TestAccountPush::body(int index) const
{
    QByteArray data = _server->requests.value(index);

    return QJsonDocument::fromJson(data.mid(data.indexOf("\r\n\r\n") + 4)).object();
}

QString TestAccountPush::path() const
{
    return wControllerFile->pathStorage() + "/device.ini";
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestAccountPush::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestAccountPush::init()
{
    _server = new TestServer;

    _server->add("/device", "\"id\"");
    _server->add("/push",   "");
    _server->add("/remove", "");

    _account = new WAccount;

    _playlist = new WPlaylist;

    _push = NULL;
}

void TestAccountPush::cleanup()
{
    delete _push;
    delete _playlist;
    delete _account;
    delete _server;

    QFile::remove(path());
}

//-------------------------------------------------------------------------------------------------

void TestAccountPush::device()
{
    create();

    QCOMPARE(_push->playlist(), _playlist);

    QTRY_VERIFY(QSettings(path(), QSettings::IniFormat).value("id").toString() == "id");

    QCOMPARE(body(0).value("p_app").toString(), QString("app"));

    QVERIFY(body(0).value("p_id").isNull());

    QVERIFY(body(0).value("p_name").toString().isEmpty() == false);

    delete _push;

    // NOTE: The next time we register the same device.
    create();

    QTRY_COMPARE(_server->requests.count(), 2);

    QCOMPARE(body(1).value("p_id").toString(), QString("id"));
}

void TestAccountPush::deviceError()
{
    _server->add("/device", "", "Content-Type: text/plain", "500 Internal Server Error");

    create();

    QTRY_COMPARE(_server->requests.count(), 1);

    QTest::qWait(10);

    QVERIFY(QFile::exists(path()) == false);

    // NOTE: The push waits for the device.
    _playlist->addSource("a");

    pushNow();

    QTest::qWait(10);

    QCOMPARE(_server->requests.count(), 1);
}

void TestAccountPush::deviceOld()
{
    QSettings(path(), QSettings::IniFormat).setValue("id", "old");

    create();

    // NOTE: The device doesn't exist anymore, so we register again and push after.
    _server->replies.remove("/device");

    _server->add("/push", "", "Content-Type: text/plain", "404 Not Found");

    _playlist->addSource("a");

    pushNow();

    QTRY_COMPARE(_server->requests.count(), 3);

    _server->add("/push",   "");
    _server->add("/device", "\"new\"");

    QTRY_COMPARE(_server->requests.count(), 4);

    QCOMPARE(body(3).value("p_device").toString(), QString("new"));
    QCOMPARE(body(3).value("p_key")   .toString(), QString("a"));
}

//-------------------------------------------------------------------------------------------------

void TestAccountPush::push()
{
    create();

    // NOTE: Nothing to push.
    pushNow();

    WTrack track("a#t=10");

    track.setTitle("title");
    track.setCover("cover");

    _playlist->addTrack(track);

    // NOTE: This waits for the device.
    pushNow();

    QTRY_COMPARE(_server->requests.count(), 2);

    QCOMPARE(body(1).value("p_device").toString(), QString("id"));
    QCOMPARE(body(1).value("p_key")   .toString(), QString("a"));
    QCOMPARE(body(1).value("p_url")   .toString(), QString("a#t=10"));
    QCOMPARE(body(1).value("p_title") .toString(), QString("title"));
    QCOMPARE(body(1).value("p_cover") .toString(), QString("cover"));

    pushNow();

    QTRY_COMPARE(_server->requests.count(), 3);
}

void TestAccountPush::pushTimer()
{
    create();

    QTRY_COMPARE(_server->requests.count(), 1);

    _playlist->addSources("a\nb");

    _playlist->moveTrack(1, 0);

    _playlist->setTrackTitle(0, "title");

    // NOTE: The updates that follow each other are sent once, after a second.
    QTRY_COMPARE(_server->requests.count(), 2);

    QCOMPARE(body(1).value("p_key")  .toString(), QString("b"));
    QCOMPARE(body(1).value("p_title").toString(), QString("title"));

    QTest::qWait(10);

    QCOMPARE(_server->requests.count(), 2);
}

//-------------------------------------------------------------------------------------------------

void TestAccountPush::remove()
{
    _playlist->addSources("a\nb#t=10\nc\nd");

    create();

    QTRY_COMPARE(_server->requests.count(), 1);

    // NOTE: The tracks we remove are sent together.
    _playlist->removeTracks(QList<int>() << 1 << 2);

    _playlist->removeTrack(1);

    QTRY_COMPARE(_server->requests.count(), 2);

    QCOMPARE(body(1).value("p_app").toString(), QString("app"));

    QJsonArray keys = body(1).value("p_keys").toArray();

    QCOMPARE(keys.count(), 3);

    QVERIFY(keys.contains("b"));
    QVERIFY(keys.contains("c"));
    QVERIFY(keys.contains("d"));
}

void TestAccountPush::removeFull()
{
    _playlist->addSources("a\nb");

    _playlist->setMaxCount(2);

    create();

    QTRY_COMPARE(_server->requests.count(), 1);

    // NOTE: A full playlist removes its last track to add another one.
    _playlist->removeTrack(1);

    QTest::qWait(10);

    QCOMPARE(_server->requests.count(), 1);

    _playlist->removeTrack(0);

    QTRY_COMPARE(_server->requests.count(), 2);
}

//-------------------------------------------------------------------------------------------------

void TestAccountPush::playlistDestroyed()
{
    create();

    delete _playlist;

    _playlist = NULL;

    QVERIFY(_push->playlist() == NULL);
}

W_TEST(TestAccountPush)

#include "TestAccountPush.moc"
