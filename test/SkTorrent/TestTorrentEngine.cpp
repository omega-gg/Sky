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
#include <QCryptographicHash>

// Sk includes
#include <WControllerFile>
#include <WControllerTorrent>

// Test includes
#include <Test.h>
#include <TestServer.h>

// Static variables

static const int ENGINE_PIECE = 32768;

//-------------------------------------------------------------------------------------------------
// ServerSeed
//-------------------------------------------------------------------------------------------------

// NOTE: This gives the files of our torrents, so we don't need other peers.
class ServerSeed : public QTcpServer
{
public:
    ServerSeed()
    {
        enabled = true;

        connect(this, &QTcpServer::newConnection, this, &ServerSeed::onConnection);

        listen(QHostAddress::LocalHost);
    }

private: // Functions
    void onConnection()
    {
        QTcpSocket * socket = nextPendingConnection();

        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);

        connect(socket, &QTcpSocket::readyRead, this, [this, socket]() { onRead(socket); });
    }

    void onRead(QTcpSocket * socket)
    {
        while (socket->peek(socket->bytesAvailable()).contains("\r\n\r\n"))
        {
            QByteArray request;

            while (request.endsWith("\r\n\r\n") == false) request.append(socket->readLine());

            requests.append(request);

            if (enabled) write(socket, request);
        }
    }

    void write(QTcpSocket * socket, const QByteArray & request)
    {
        QByteArray data = files.value(QUrl(request.split(' ').at(1)).path());

        int index = request.toLower().indexOf("range: bytes=") + 13;

        QList<QByteArray> range = request.mid(index, request.indexOf('\r', index) - index)
                                         .split('-');

        int begin = range.first().toInt();
        int end   = range.last ().toInt();

        socket->write("HTTP/1.1 206 Partial Content\r\nContent-Range: bytes "
                      + range.join('-') + '/' + QByteArray::number(data.length())
                      + "\r\nContent-Length: " + QByteArray::number(end - begin + 1)
                      + "\r\n\r\n" + data.mid(begin, end - begin + 1));
    }

public: // Variables
    QHash<QString, QByteArray> files;

    QList<QByteArray> requests;

    // NOTE: Without this we never reply.
    bool enabled;
};

//-------------------------------------------------------------------------------------------------
// TestTorrentEngine
//-------------------------------------------------------------------------------------------------

class TestTorrentEngine : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void load_data();
    void load     ();

    void loadShared ();
    void loadCached ();
    void loadInvalid();
    void loadIndex  ();

    void stream      ();
    void streamSeek  ();
    void streamCached();

    void magnet       ();
    void magnetInvalid();

    void proxy_data();
    void proxy     ();

    void clearSource();
    void sizeMax    ();
    void clearCache ();

private: // Functions
    // NOTE: This creates a torrent with two files, and returns its url.
    QString create(const QString & name);

    WTorrentReply * get(const QString & url, WTorrent::Mode mode = WTorrent::Default);

    bool wait(WTorrentReply * reply);

    void seek(WTorrent * torrent, qint64 position);

    // NOTE: A piece can be finished before it's on the disk, so we retry this one.
    QByteArray read(const QString & path);

    // NOTE: The folders in the cache of the engine.
    int count() const;

private: // Variables
    TestServer * _server;
    ServerSeed * _seed;

    // NOTE: The parent of our replies.
    QObject * _parent;

    QByteArray _dataA;
    QByteArray _dataB;

    QString _path;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestTorrentEngine::create(const QString & name)
{
    QByteArray text = name.toUtf8();

    // NOTE: Each torrent has its own content.
    _dataA = QByteArray(100000, 'a').replace(0, text.length(), text);
    _dataB = QByteArray(150000, 'b').replace(0, text.length(), text);

    _seed->files.insert("/" + name + "/a.mkv", _dataA);
    _seed->files.insert("/" + name + "/b.txt", _dataB);

    QByteArray data = _dataA + _dataB;

    QByteArray pieces;

    for (int i = 0; i < data.length(); i += ENGINE_PIECE)
    {
        pieces.append(QCryptographicHash::hash(data.mid(i, ENGINE_PIECE),
                                               QCryptographicHash::Sha1));
    }

    QByteArray url = "http://127.0.0.1:" + QByteArray::number(_seed->serverPort()) + '/';

    // NOTE: It's private, so we don't look for other peers.
    QByteArray torrent = "d4:infod5:filesl"
                         "d6:lengthi100000e4:pathl5:a.mkveed6:lengthi150000e4:pathl5:b.txteee"
                         "4:name" + QByteArray::number(text.length()) + ':' + text +
                         "12:piece lengthi32768e"
                         "6:pieces" + QByteArray::number(pieces.length()) + ':' + pieces +
                         "7:privatei1ee"
                         "8:url-list" + QByteArray::number(url.length()) + ':' + url + 'e';

    _server->add('/' + name + ".torrent", torrent);

    return _server->url('/' + name + ".torrent");
}

WTorrentReply * TestTorrentEngine::get(const QString & url, WTorrent::Mode mode)
{
    return wControllerTorrent->getTorrent(url, _parent, mode);
}

bool TestTorrentEngine::wait(WTorrentReply * reply)
{
    QSignalSpy spy(reply, SIGNAL(loaded(WTorrentReply *)));

    return (reply->torrent()->isLoaded() || spy.wait());
}

void TestTorrentEngine::seek(WTorrent * torrent, qint64 position)
{
    // NOTE: We don't want the libtorrent headers.
    QObject * engine = wControllerTorrent->property("engine").value<QObject *>();

    QMetaObject::invokeMethod(engine, "seek", Q_ARG(WTorrent *, torrent), Q_ARG(qint64, position));
}

QByteArray TestTorrentEngine::read(const QString & path)
{
    QFile file(path);

    if (file.open(QIODevice::ReadOnly)) return file.readAll();
    else                                return QByteArray();
}

int TestTorrentEngine::count() const
{
    return QDir(_path).entryList(QDir::Dirs | QDir::NoDotAndDotDot).count();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestTorrentEngine::initTestCase()
{
    _path = wControllerFile->pathStorage() + "/torrents";

    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, _path);
    }
}

void TestTorrentEngine::init()
{
    _server = new TestServer;
    _seed   = new ServerSeed;
    _parent = new QObject;

#ifdef Q_OS_WIN
    // NOTE: The session listens on every address, so Windows asks the user to allow it.
    //       We skip from here because Qt Test skips the next classes from initTestCase.
    if (qEnvironmentVariableIsSet("CI") == false) QSKIP("This only runs on the CI");
#endif
}

void TestTorrentEngine::cleanup()
{
    delete _parent;
    delete _seed;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestTorrentEngine::load_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("fragment");
    QTest::addColumn<int>    ("mode");
    QTest::addColumn<bool>   ("fileA");
    QTest::addColumn<bool>   ("fileB");

    int normal     = WTorrent::Default;
    int sequential = WTorrent::Sequential;

    QTest::newRow("all")        << "loadA" << ""       << normal     << true  << true;
    QTest::newRow("first")      << "loadB" << "#1.mkv" << normal     << true  << false;
    QTest::newRow("second")     << "loadC" << "#2"     << normal     << false << true;
    QTest::newRow("sequential") << "loadD" << "#1"     << sequential << true  << false;
}

void TestTorrentEngine::load()
{
    QFETCH(QString, name);
    QFETCH(QString, fragment);
    QFETCH(int,     mode);
    QFETCH(bool,    fileA);
    QFETCH(bool,    fileB);

    WTorrentReply * reply = get(create(name) + fragment, static_cast<WTorrent::Mode> (mode));

    QSignalSpy spyAdded (reply, SIGNAL(added (WTorrentReply *)));
    QSignalSpy spyBuffer(reply, SIGNAL(buffer(qint64, qint64)));

    QVERIFY(wait(reply));

    WTorrent * torrent = reply->torrent();

    QCOMPARE(torrent->error(), QString());

    QCOMPARE(spyAdded.count(), 1);

    QVERIFY(spyBuffer.count() > 1);

    QStringList paths = torrent->paths();

    QCOMPARE(paths.count(), int(fileA) + int(fileB));

    qint64 size = 0;

    if (fileA)
    {
        QCOMPARE(QFileInfo(paths.first()).fileName(), QString("1.mkv"));

        QTRY_VERIFY(read(paths.first()) == _dataA);

        size += _dataA.length();
    }

    if (fileB)
    {
        QCOMPARE(QFileInfo(paths.last()).fileName(), QString("2.txt"));

        QTRY_VERIFY(read(paths.last()) == _dataB);

        size += _dataB.length();
    }

    QCOMPARE(torrent->size(), size);

    QCOMPARE(torrent->bufferPieces(), size);
}

// NOTE: These share the same torrent in the session.
void TestTorrentEngine::loadShared()
{
    QString url = create("shared");

    WTorrentReply * replyA = get(url + "#1");
    WTorrentReply * replyB = get(url + "#2");
    WTorrentReply * replyC = get(url + "#2", WTorrent::Stream);

    QVERIFY(wait(replyA));
    QVERIFY(wait(replyB));
    QVERIFY(wait(replyC));

    QTRY_VERIFY(read(replyA->torrent()->paths().first()) == _dataA);
    QTRY_VERIFY(read(replyB->torrent()->paths().first()) == _dataB);

    QCOMPARE(replyB->torrent()->paths(), replyC->torrent()->paths());
}

void TestTorrentEngine::loadCached()
{
    QString url = create("cached");

    WTorrentReply * reply = get(url);

    QVERIFY(wait(reply));

    QPointer<WTorrent> torrent = reply->torrent();

    QStringList paths = torrent->paths();

    delete reply;

    // NOTE: The engine is done with this one.
    QTRY_VERIFY(torrent == NULL);

    // NOTE: This is the time it takes to remove the torrent from the session.
    QTest::qWait(300);

    _seed->requests.clear();

    reply = get(url);

    QVERIFY(wait(reply));

    QCOMPARE(reply->torrent()->paths(), paths);

    QTRY_VERIFY(read(paths.first()) == _dataA);

    QCOMPARE(_seed->requests.count(), 0);
}

void TestTorrentEngine::loadInvalid()
{
    _server->add("/invalid.torrent", "none");

    WTorrentReply * replyA = get(_server->url("/invalid.torrent"));
    WTorrentReply * replyB = get(_server->url("/invalid.torrent"), WTorrent::Stream);

    QVERIFY(wait(replyA));

    QTRY_VERIFY(replyB->torrent()->hasError());

    QCOMPARE(replyA->torrent()->error(), QString("Failed to load torrent."));
    QCOMPARE(replyB->torrent()->error(), QString("Failed to load torrent."));
}

// NOTE: The torrent doesn't have this file.
void TestTorrentEngine::loadIndex()
{
    WTorrentReply * reply = get(create("index") + "#3");

    QVERIFY(wait(reply));

    QVERIFY(reply->torrent()->paths().isEmpty());

    QCOMPARE(reply->torrent()->size(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestTorrentEngine::stream()
{
    // NOTE: Without an index we stream the first file.
    WTorrentReply * reply = get(create("stream"), WTorrent::Stream);

    QSignalSpy spy(reply, SIGNAL(buffer(qint64, qint64)));

    QVERIFY(wait(reply));

    WTorrent * torrent = reply->torrent();

    QCOMPARE(torrent->size(), _dataA.length());

    QCOMPARE(torrent->bufferPieces(), torrent->size());
    QCOMPARE(torrent->bufferBlocks(), torrent->size());

    QTRY_VERIFY(read(torrent->paths().first()) == _dataA);

    qint64 bytes = 0;

    // NOTE: The buffer never goes back.
    for (int i = 0; i < spy.count(); i++)
    {
        qint64 current = spy.at(i).last().toLongLong();

        QVERIFY(current >= bytes);

        bytes = current;
    }
}

void TestTorrentEngine::streamSeek()
{
    _seed->enabled = false;

    // NOTE: The second file starts inside a piece.
    WTorrentReply * reply = get(create("seek") + "#2", WTorrent::Stream);

    QSignalSpy spyAdded(reply, SIGNAL(added(WTorrentReply *)));
    QSignalSpy spySeek (reply, SIGNAL(seek (qint64, qint64)));

    QTRY_COMPARE(spyAdded.count(), 1);

    WTorrent * torrent = reply->torrent();

    QCOMPARE(torrent->bufferBlocks(), 0);

    seek(torrent, 100000);

    QTRY_COMPARE(spySeek.count(), 1);

    // NOTE: We start at the beginning of the block.
    QVERIFY(torrent->bufferBlocks() <= 100000);
    QVERIFY(torrent->bufferBlocks() >  100000 - 16384);
}

void TestTorrentEngine::streamCached()
{
    QString url = create("streamCached");

    QVERIFY(wait(get(url + "#2")));

    WTorrentReply * reply = get(url + "#2", WTorrent::Stream);

    QSignalSpy spy(reply, SIGNAL(seek(qint64, qint64)));

    QVERIFY(wait(reply));

    QCOMPARE(reply->torrent()->bufferBlocks(), _dataB.length());

    // NOTE: We have the whole file.
    seek(reply->torrent(), 1000);

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(reply->torrent()->bufferBlocks(), _dataB.length());
}

//-------------------------------------------------------------------------------------------------

// NOTE: Nobody has this torrent, so we never get its data.
void TestTorrentEngine::magnet()
{
    QString url = "magnet:?xt=urn:btih:0123456789012345678901234567890123456789";

    WMagnetReply * replyA = wControllerTorrent->getMagnet(url, _parent);
    WMagnetReply * replyB = wControllerTorrent->getMagnet(url, _parent);

    QSignalSpy spy(replyA, SIGNAL(loaded(WMagnetReply *)));

    QCOMPARE(replyA->magnet(), replyB->magnet());

    QTest::qWait(100);

    QCOMPARE(spy.count(), 0);

    QPointer<WMagnet> magnet = replyA->magnet();

    delete replyA;
    delete replyB;

    QTRY_VERIFY(magnet == NULL);
}

void TestTorrentEngine::magnetInvalid()
{
    WMagnetReply * reply = wControllerTorrent->getMagnet("magnet:?a", _parent);

    QSignalSpy spy(reply, SIGNAL(loaded(WMagnetReply *)));

    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(reply->magnet()->data().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestTorrentEngine::proxy_data()
{
    QTest::addColumn<QString>   ("host");
    QTest::addColumn<QByteArray>("header");

    QTest::newRow("host") << "127.0.0.1" << QByteArray();

    QTest::newRow("user") << "user@127.0.0.1"
                          << "Proxy-Authorization: Basic "
                             + QByteArray("user:password").toBase64();
}

void TestTorrentEngine::proxy()
{
    QFETCH(QString,    host);
    QFETCH(QByteArray, header);

    TestServer server;

    wControllerTorrent->setProxy(host, server.serverPort(), "password");

    get(create(QByteArray("proxy-") + QTest::currentDataTag()));

    bool ok = QTest::qWaitFor([&server]() { return server.requests.count(); });

    wControllerTorrent->clearProxy();

    QVERIFY(ok);

    QVERIFY(server.requests.first().contains(header));

    QCOMPARE(_seed->requests.count(), 0);
}

//-------------------------------------------------------------------------------------------------

void TestTorrentEngine::clearSource()
{
    QString url = create("source");

    WTorrentReply * reply = get(url);

    QVERIFY(wait(reply));

    QString path = reply->torrent()->paths().first();

    delete reply;

    QTRY_VERIFY(QFile::exists(path));

    wControllerTorrent->clearSource(url);

    QTRY_VERIFY(QFile::exists(path) == false);
}

void TestTorrentEngine::sizeMax()
{
    QVERIFY(count() > 1);

    // NOTE: There is no room for our torrents.
    wControllerTorrent->setSizeMax(1);

    QTRY_COMPARE(count(), 0);

    wControllerTorrent->setSizeMax(qint64(1048576) * 1000);
}

void TestTorrentEngine::clearCache()
{
    WTorrentReply * reply = get(create("cache"));

    QVERIFY(wait(reply));

    delete reply;

    wControllerTorrent->setOptions(100, 0, 0);

    QCOMPARE(count(), 1);

    wControllerTorrent->clearCache();

    QTRY_VERIFY(QFile::exists(_path) == false);
}

W_TEST(TestTorrentEngine)

#include "TestTorrentEngine.moc"
