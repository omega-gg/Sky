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
#include <QTcpServer>

// Sk includes
#include <WAbstractLoader>
#include <WCache>
#include <WControllerDownload>
#include <WControllerFile>
#include <WControllerTorrent>

// Test includes
#include <Test.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// LoaderPending
//-------------------------------------------------------------------------------------------------

// NOTE: This loader never replies.
class LoaderPending : public WAbstractLoader
{
protected: // WAbstractLoader implementation
    /* virtual */ QIODevice * load(WRemoteData * data)
    {
        urls.append(data->url());

        return new QBuffer;
    }

public: // Variables
    QStringList urls;
};

//-------------------------------------------------------------------------------------------------
// TestControllerTorrent
//-------------------------------------------------------------------------------------------------

// NOTE: We never load a valid torrent, so the engine doesn't start its session.
class TestControllerTorrent : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase   ();
    void cleanupTestCase();

    void init   ();
    void cleanup();

    void properties();

    void registerPort    ();
    void registerPortBusy();

    void getTorrent();

    void getTorrentIndex_data();
    void getTorrentIndex     ();

    void getTorrentShared();
    void getTorrentFile  ();
    void getTorrentError ();
    void getTorrentAbort ();

    void getMagnet      ();
    void getMagnetShared();
    void getMagnetError ();

    void loaders();

    void clearTorrents();

    void session();

private: // Functions
    // NOTE: This waits until the file is in the cache.
    bool addCache(const QString & url, const QByteArray & data);

private: // Variables
    TestServer * _server;

    // NOTE: The parent of our replies.
    QObject * _parent;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestControllerTorrent::addCache(const QString & url, const QByteArray & data)
{
    wControllerFile->addCache(url, data);

    return QTest::qWaitFor([url]()
    {
        return (wControllerFile->getFileUrl(url).isEmpty() == false);
    });
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::initTestCase()
{
    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, wControllerFile->pathStorage() + "/torrents");
    }

    WCache * cache = new WCache(wControllerFile->pathStorage() + "/cacheTorrent", 1048576);

    wControllerFile->setCache(cache);

    // NOTE: The cache answers once its index is loaded.
    QSignalSpy spy(cache, SIGNAL(filesCleared()));

    cache->clearFiles();

    QVERIFY(spy.wait());
}

void TestControllerTorrent::cleanupTestCase()
{
    // NOTE: This deletes our cache.
    wControllerFile->setCache(NULL);
}

void TestControllerTorrent::init()
{
    _server = new TestServer;
    _parent = new QObject;
}

void TestControllerTorrent::cleanup()
{
    delete _parent;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::properties()
{
    QCOMPARE(wControllerTorrent->port(), 8000);

    QCOMPARE(wControllerTorrent->sizeMax(), qint64(1048576) * 1000);

    QVERIFY(wControllerTorrent->engine());

    QSignalSpy spy(wControllerTorrent, SIGNAL(portChanged()));

    for (int i = 0; i < 2; i++)
    {
        wControllerTorrent->setPort(9000);

        wControllerTorrent->setSizeMax(1000);
    }

    QCOMPARE(wControllerTorrent->port(), 9000);

    QCOMPARE(wControllerTorrent->sizeMax(), 1000);

    QCOMPARE(spy.count(), 1);

    wControllerTorrent->setPort   (8000);
    wControllerTorrent->setSizeMax(qint64(1048576) * 1000);
}

//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::registerPort()
{
    int portA = wControllerTorrent->registerPort();
    int portB = wControllerTorrent->registerPort();

    QVERIFY(portA >= 8000);
    QVERIFY(portB > portA);

    wControllerTorrent->unregisterPort(portA);

    QCOMPARE(wControllerTorrent->registerPort(), portA);

    wControllerTorrent->unregisterPort(portA);
    wControllerTorrent->unregisterPort(portB);
}

// NOTE: Another application is using the port.
void TestControllerTorrent::registerPortBusy()
{
    QTcpServer server;

    QVERIFY(server.listen(QHostAddress::LocalHost));

    wControllerTorrent->setPort(server.serverPort());

    int port = wControllerTorrent->registerPort();

    QVERIFY(port > server.serverPort());

    wControllerTorrent->unregisterPort(port);

    wControllerTorrent->setPort(8000);
}

//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::getTorrent()
{
    QString url = _server->url("/a.torrent");

    WTorrentReply * reply = wControllerTorrent->getTorrent(url, _parent, WTorrent::Sequential);

    QCOMPARE(reply->parent(), _parent);

    WTorrent * torrent = reply->torrent();

    QCOMPARE(torrent->url(), url);

    QCOMPARE(torrent->index(), -1);

    QCOMPARE(torrent->mode(), WTorrent::Sequential);

    QVERIFY(torrent->isDefault() == false);
    QVERIFY(torrent->isSequential());
    QVERIFY(torrent->isStream  () == false);

    QVERIFY(torrent->isLoaded() == false);
    QVERIFY(torrent->hasError() == false);

    QVERIFY(torrent->paths().isEmpty());

    QCOMPARE(torrent->size    (), 0);
    QCOMPARE(torrent->progress(), 0);

    QCOMPARE(torrent->bufferPieces(), 0);
    QCOMPARE(torrent->bufferBlocks(), 0);

    QCOMPARE(torrent->download(), 0);
    QCOMPARE(torrent->upload  (), 0);

    QCOMPARE(torrent->seeds(), 0);
    QCOMPARE(torrent->peers(), 0);

    // NOTE: Without a parent the reply belongs to the controller.
    reply = wControllerTorrent->getTorrent(url);

    QCOMPARE(reply->parent(), wControllerTorrent);

    delete reply;
}

void TestControllerTorrent::getTorrentIndex_data()
{
    QTest::addColumn<QString>("fragment");
    QTest::addColumn<int>    ("index");

    QTest::newRow("none")   << ""       << -1;
    QTest::newRow("first")  << "#1"     <<  0;
    QTest::newRow("second") << "#2"     <<  1;
    QTest::newRow("file")   << "#3.mkv" <<  2;
    QTest::newRow("zero")   << "#0"     << -1;
    QTest::newRow("text")   << "#a.mkv" << -1;
}

void TestControllerTorrent::getTorrentIndex()
{
    QFETCH(QString, fragment);
    QFETCH(int,     index);

    QString url = _server->url("/a.torrent");

    WTorrent * torrent = wControllerTorrent->getTorrent(url + fragment, _parent)->torrent();

    QCOMPARE(torrent->url  (), url);
    QCOMPARE(torrent->index(), index);
}

void TestControllerTorrent::getTorrentShared()
{
    QString url = _server->url("/a.torrent");

    WTorrentReply * replyA = wControllerTorrent->getTorrent(url, _parent);
    WTorrentReply * replyB = wControllerTorrent->getTorrent(url, _parent);
    WTorrentReply * replyC = wControllerTorrent->getTorrent(url, _parent, WTorrent::Stream);

    QCOMPARE(replyA->torrent(), replyB->torrent());

    QVERIFY(replyA->torrent() != replyC->torrent());

    QPointer<WTorrent> torrent = replyA->torrent();

    delete replyA;

    QVERIFY(torrent);

    delete replyB;

    QVERIFY(torrent == NULL);
}

void TestControllerTorrent::getTorrentFile()
{
    QString url = _server->url("/a.torrent");

    WTorrentReply * replyA = wControllerTorrent->getTorrent(url + "#2.mkv", _parent);
    WTorrentReply * replyB = wControllerTorrent->getTorrent(url,            _parent);

    QCOMPARE(replyA->torrent()->index(), 1);

    // FIXME: We get the torrent of the second file because we compare the urls without the index.
    QEXPECT_FAIL("", "We don't get the whole torrent", Continue);

    QCOMPARE(replyB->torrent()->index(), -1);
}

void TestControllerTorrent::getTorrentError()
{
    _server->add("/a.torrent", QByteArray(), "Content-Type: text/plain", "404 Not Found");
    _server->add("/b.torrent", QByteArray());

    WTorrentReply * replyA = wControllerTorrent->getTorrent(_server->url("/a.torrent"), _parent);
    WTorrentReply * replyB = wControllerTorrent->getTorrent(_server->url("/b.torrent"), _parent);

    QSignalSpy spyA(replyA, SIGNAL(loaded(WTorrentReply *)));
    QSignalSpy spyB(replyB, SIGNAL(loaded(WTorrentReply *)));

    QTRY_COMPARE(spyA.count(), 1);
    QTRY_COMPARE(spyB.count(), 1);

    QVERIFY(replyA->torrent()->hasError());

    QVERIFY(replyA->torrent()->error().isEmpty() == false);

    // NOTE: An empty file is not an error, but we have no path.
    QVERIFY(replyB->torrent()->hasError() == false);

    QVERIFY(replyB->torrent()->paths().isEmpty());
}

void TestControllerTorrent::getTorrentAbort()
{
    QString url = _server->url("/a.torrent");

    QPointer<WTorrent> torrent = wControllerTorrent->getTorrent(url, _parent)->torrent();

    QTRY_COMPARE(_server->requests.count(), 1);

    delete _parent;

    _parent = NULL;

    QVERIFY(torrent == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::getMagnet()
{
    QVERIFY(addCache("magnet:?a", "torrent"));

    WMagnetReply * reply = wControllerTorrent->getMagnet("magnet:?a", _parent);

    QSignalSpy spy(reply, SIGNAL(loaded(WMagnetReply *)));

    QCOMPARE(reply->magnet()->url(), QString("magnet:?a"));

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(reply->magnet()->data(), QByteArray("torrent"));

    QVERIFY(reply->magnet()->hasError() == false);

    QVERIFY(reply->magnet()->error().isEmpty());
}

void TestControllerTorrent::getMagnetShared()
{
    QVERIFY(addCache("magnet:?b", "torrent"));

    WMagnetReply * replyA = wControllerTorrent->getMagnet("magnet:?b", _parent);
    WMagnetReply * replyB = wControllerTorrent->getMagnet("magnet:?b", _parent);

    QCOMPARE(replyA->magnet(), replyB->magnet());

    QSignalSpy spy(replyB, SIGNAL(loaded(WMagnetReply *)));

    QTRY_COMPARE(spy.count(), 1);

    // NOTE: This one is already loaded.
    WMagnetReply * replyC = wControllerTorrent->getMagnet("magnet:?b", _parent);

    QCOMPARE(replyC->magnet(), replyA->magnet());

    QPointer<WMagnet> magnet = replyA->magnet();

    delete replyA;
    delete replyB;

    QVERIFY(magnet);

    delete replyC;

    QVERIFY(magnet == NULL);
}

void TestControllerTorrent::getMagnetError()
{
    QVERIFY(addCache("magnet:?c", "torrent"));

    QVERIFY(QFile::remove(wControllerFile->getFileUrl("magnet:?c")));

    WMagnetReply * reply = wControllerTorrent->getMagnet("magnet:?c", _parent);

    QSignalSpy spy(reply, SIGNAL(loaded(WMagnetReply *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(reply->magnet()->hasError());

    QVERIFY(reply->magnet()->data().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::loaders()
{
    LoaderPending loaderA;
    LoaderPending loaderB;

    wControllerTorrent->registerLoader(WBackendNetQuery::TypeDefault, &loaderA);
    wControllerTorrent->registerLoader(WBackendNetQuery::TypeTorrent, &loaderB);

    wControllerTorrent->getTorrent("http://a.gg/a.torrent", _parent);
    wControllerTorrent->getTorrent("magnet:?d",             _parent);

    QTRY_COMPARE(loaderA.urls, QStringList("http://a.gg/a.torrent"));
    QTRY_COMPARE(loaderB.urls, QStringList("magnet:?d"));

    delete _parent;

    _parent = NULL;

    wControllerTorrent->unregisterLoader(WBackendNetQuery::TypeTorrent);

    wControllerTorrent->unregisterLoaders();
}

//-------------------------------------------------------------------------------------------------

void TestControllerTorrent::clearTorrents()
{
    QVERIFY(addCache("magnet:?e", "torrent"));
    QVERIFY(addCache("magnet:?f", "torrent"));

    _server->add("/b.torrent", QByteArray());

    QPointer<WTorrentReply> replyA = wControllerTorrent->getTorrent(_server->url("/a.torrent"));
    QPointer<WTorrentReply> replyB = wControllerTorrent->getTorrent(_server->url("/b.torrent"));

    QPointer<WMagnetReply> magnetA = wControllerTorrent->getMagnet("magnet:?e");

    QSignalSpy spyTorrent(replyB,  SIGNAL(loaded(WTorrentReply *)));
    QSignalSpy spyMagnet (magnetA, SIGNAL(loaded(WMagnetReply  *)));

    QTRY_COMPARE(spyTorrent.count(), 1);
    QTRY_COMPARE(spyMagnet .count(), 1);

    // NOTE: This one is still loading.
    QPointer<WMagnetReply> magnetB = wControllerTorrent->getMagnet("magnet:?f");

    wControllerTorrent->clearTorrents();

    QVERIFY(replyA == NULL);
    QVERIFY(replyB == NULL);

    QVERIFY(magnetA == NULL);
    QVERIFY(magnetB == NULL);
}

//-------------------------------------------------------------------------------------------------

// NOTE: These are kept for later when the session is not there.
void TestControllerTorrent::session()
{
    wControllerTorrent->setOptions(100, 10, 10);

    wControllerTorrent->setProxy("127.0.0.1",      8080);
    wControllerTorrent->setProxy("name@127.0.0.1", 8080, "password");

    wControllerTorrent->clearProxy();

    wControllerTorrent->clearSource("http://a.gg/a.torrent");

    wControllerTorrent->clearCache();

    // NOTE: The options are back to their default.
    wControllerTorrent->setOptions(-1, 0, 0);
}

W_TEST(TestControllerTorrent)

#include "TestControllerTorrent.moc"
