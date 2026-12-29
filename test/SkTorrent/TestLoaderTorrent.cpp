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
#include <WControllerDownload>
#include <WControllerFile>
#include <WControllerTorrent>
#include <WLoaderTorrent>

// Test includes
#include <Test.h>

//-------------------------------------------------------------------------------------------------
// TestLoaderTorrent
//-------------------------------------------------------------------------------------------------

// NOTE: Our magnets are in the cache, so we don't need a session.
class TestLoaderTorrent : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase   ();
    void cleanupTestCase();

    void init   ();
    void cleanup();

    void load     ();
    void loadError();
    void loadClear();

    void abort();

private: // Functions
    // NOTE: This waits until the magnet is in the cache.
    void addCache(const QString & url);

    WRemoteData * get(const QString & url);

private: // Variables
    WLoaderTorrent * _loader;

    // NOTE: The parent of our queries.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestLoaderTorrent::addCache(const QString & url)
{
    wControllerFile->addCache(url, "torrent");

    QTest::qWaitFor([url]()
    {
        return (wControllerFile->getFileUrl(url).isEmpty() == false);
    });
}

WRemoteData * TestLoaderTorrent::get(const QString & url)
{
    return wControllerDownload->getData(_loader, url, _parent);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestLoaderTorrent::initTestCase()
{
    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, wControllerFile->pathStorage() + "/torrents");
    }

    WCache * cache = new WCache(wControllerFile->pathStorage() + "/cacheLoader", 1048576);

    wControllerFile->setCache(cache);

    // NOTE: The cache answers once its index is loaded.
    QSignalSpy spy(cache, SIGNAL(filesCleared()));

    cache->clearFiles();

    QVERIFY(spy.wait());
}

void TestLoaderTorrent::cleanupTestCase()
{
    // NOTE: This deletes our cache.
    wControllerFile->setCache(NULL);
}

void TestLoaderTorrent::init()
{
    _loader = new WLoaderTorrent;
    _parent = new QObject;
}

void TestLoaderTorrent::cleanup()
{
    delete _parent;
    delete _loader;
}

//-------------------------------------------------------------------------------------------------

void TestLoaderTorrent::load()
{
    addCache("magnet:?a");

    WRemoteData * data = get("magnet:?a");

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->hasError() == false);

    QCOMPARE(data->readAll(), QByteArray("torrent"));
}

void TestLoaderTorrent::loadError()
{
    addCache("magnet:?b");

    QVERIFY(QFile::remove(wControllerFile->getFileUrl("magnet:?b")));

    WRemoteData * data = get("magnet:?b");

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->hasError());

    QVERIFY(data->readAll().isEmpty());
}

// NOTE: The controller deletes the reply that we are waiting for.
void TestLoaderTorrent::loadClear()
{
    addCache("magnet:?c");

    WRemoteData * data = get("magnet:?c");

    QSignalSpy spy(data, SIGNAL(loaded(WRemoteData *)));

    // NOTE: We wait for the reply of the loader, the magnet is not there yet.
    QTRY_VERIFY(_loader->findChild<WMagnetReply *>());

    wControllerTorrent->clearTorrents();

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(data->readAll().isEmpty());
}

void TestLoaderTorrent::abort()
{
    addCache("magnet:?d");

    WRemoteData * data = get("magnet:?d");

    QTRY_VERIFY(_loader->findChild<WMagnetReply *>());

    delete data;

    QVERIFY(_loader->findChild<WMagnetReply *>() == NULL);
}

W_TEST(TestLoaderTorrent)

#include "TestLoaderTorrent.moc"
