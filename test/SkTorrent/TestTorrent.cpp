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
#include <WCache>
#include <WControllerFile>
#include <WControllerTorrent>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestTorrent
//-------------------------------------------------------------------------------------------------

// NOTE: We send the events of the engine ourselves, on a torrent that is still loading.
class TestTorrent : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void add     ();
    void progress();
    void buffer  ();
    void seek    ();
    void finished();
    void error   ();

    void magnet();

private: // Variables
    TestServer * _server;

    WTorrentReply * _reply;
    WTorrent      * _torrent;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestTorrent::initTestCase()
{
    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, wControllerFile->pathStorage() + "/torrents");
    }
}

void TestTorrent::init()
{
    _server = new TestServer;

    _reply = wControllerTorrent->getTorrent(_server->url("/a.torrent"));

    _torrent = _reply->torrent();
}

void TestTorrent::cleanup()
{
    delete _reply;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestTorrent::add()
{
    QSignalSpy spy(_reply, SIGNAL(added(WTorrentReply *)));

    WTorrentEventAdd event(QStringList() << "a" << "b", 100);

    QVERIFY(QCoreApplication::sendEvent(_torrent, &event));

    QCOMPARE(_torrent->paths(), QStringList() << "a" << "b");

    QCOMPARE(_torrent->size(), 100);

    QCOMPARE(spy.count(), 1);
}

void TestTorrent::progress()
{
    QSignalSpy spy(_reply, SIGNAL(progress(qint64, qint64)));

    WTorrentEventAdd eventAdd(QStringList("a"), 100);

    QCoreApplication::sendEvent(_torrent, &eventAdd);

    WTorrentEventProgress event(50, 1, 2, 3, 4);

    QVERIFY(QCoreApplication::sendEvent(_torrent, &event));

    QCOMPARE(_torrent->progress(), 50);
    QCOMPARE(_torrent->download(), 1);
    QCOMPARE(_torrent->upload  (), 2);
    QCOMPARE(_torrent->seeds   (), 3);
    QCOMPARE(_torrent->peers   (), 4);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(spy.first(), QVariantList() << qint64(50) << qint64(100));
}

void TestTorrent::buffer()
{
    QSignalSpy spy(_reply, SIGNAL(buffer(qint64, qint64)));

    WTorrentEventBuffer event(10, 20);

    QVERIFY(QCoreApplication::sendEvent(_torrent, &event));

    QCOMPARE(_torrent->bufferPieces(), 10);
    QCOMPARE(_torrent->bufferBlocks(), 20);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(spy.first(), QVariantList() << qint64(10) << qint64(20));
}

void TestTorrent::seek()
{
    QSignalSpy spyBuffer(_reply, SIGNAL(buffer(qint64, qint64)));
    QSignalSpy spySeek  (_reply, SIGNAL(seek  (qint64, qint64)));

    WTorrentEventSeek event(10, 20);

    QVERIFY(QCoreApplication::sendEvent(_torrent, &event));

    QCOMPARE(_torrent->bufferPieces(), 10);
    QCOMPARE(_torrent->bufferBlocks(), 20);

    QCOMPARE(spyBuffer.count(), 0);
    QCOMPARE(spySeek  .count(), 1);
}

void TestTorrent::finished()
{
    QSignalSpy spy(_reply, SIGNAL(loaded(WTorrentReply *)));

    WTorrentEvent event(WTorrent::EventFinished);

    QVERIFY(QCoreApplication::sendEvent(_torrent, &event));

    QVERIFY(_torrent->isLoaded());

    QVERIFY(_torrent->hasError() == false);

    QCOMPARE(spy.count(), 1);
}

void TestTorrent::error()
{
    QSignalSpy spy(_reply, SIGNAL(loaded(WTorrentReply *)));

    WTorrentEventValue event(WTorrent::EventError, "failed");

    QVERIFY(QCoreApplication::sendEvent(_torrent, &event));

    QVERIFY(_torrent->isLoaded() == false);

    QVERIFY(_torrent->hasError());

    QCOMPARE(_torrent->error(), QString("failed"));

    QCOMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestTorrent::magnet()
{
    WCache * cache = new WCache(wControllerFile->pathStorage() + "/cacheMagnet", 1048576);

    wControllerFile->setCache(cache);

    // NOTE: The cache answers once its index is loaded.
    QSignalSpy spyCache(cache, SIGNAL(filesCleared()));

    cache->clearFiles();

    QVERIFY(spyCache.wait());

    wControllerFile->addCache("magnet:?a", "a");

    QTRY_VERIFY(wControllerFile->getFileUrl("magnet:?a").isEmpty() == false);

    WMagnetReply * reply = wControllerTorrent->getMagnet("magnet:?a");

    QSignalSpy spy(reply, SIGNAL(loaded(WMagnetReply *)));

    QTRY_COMPARE(spy.count(), 1);

    WMagnet * magnet = reply->magnet();

    WTorrentEventMagnet event("b");

    QVERIFY(QCoreApplication::sendEvent(magnet, &event));

    QCOMPARE(magnet->data(), QByteArray("b"));

    QCOMPARE(spy.count(), 2);

    WTorrentEventValue eventError(WTorrent::EventError, "failed");

    QVERIFY(QCoreApplication::sendEvent(magnet, &eventError));

    QCOMPARE(magnet->error(), QString("failed"));

    QCOMPARE(spy.count(), 3);

    delete reply;

    // NOTE: This deletes our cache.
    wControllerFile->setCache(NULL);
}

W_TEST(TestTorrent)

#include "TestTorrent.moc"
