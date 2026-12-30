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
#include <QTcpSocket>

// Sk includes
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WControllerTorrent>
#include <WHookTorrent>

// Test includes
#include <Test.h>
#include <TestPlayerBackend.h>
#include <TestServer.h>

// Static variables

static const int HOOK_SIZE = 200000;

// NOTE: The hook keeps this much of what it has, until the end of the file.
static const int HOOK_BUFFER = 65536;

//-------------------------------------------------------------------------------------------------
// TestHookTorrent
//-------------------------------------------------------------------------------------------------

// NOTE: The torrent file never loads, we send the events of the engine ourselves.
class TestHookTorrent : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void play       ();
    void playTime   ();
    void playLoaded ();
    void playMissing();
    void playAudio  ();

    void error       ();
    void errorLoading();
    void errorServer ();

    void pause       ();
    void pauseLoading();

    void stop       ();
    void stopBackend();
    void stopClear  ();

    void replay();
    void seek  ();

    void loadSource        ();
    void loadSourceStarting();
    void loadSourcePlaying ();
    void loadSourcePaused  ();

    void read();

    void readRange_data();
    void readRange     ();

    void readSeek  ();
    void readAgain ();
    void readClosed();
    void readStop  ();

private: // Functions
    WTorrent * torrent();

    // NOTE: The torrent has our file.
    void add(const QString & path);

    void buffer(qint64 bytes);

    // NOTE: This plays until the backend has started.
    void start();

    // NOTE: A player that reads our file.
    QTcpSocket * request(const QByteArray & range = QByteArray());

    void send(QTcpSocket * socket);

    // NOTE: This waits for this many bytes after the header.
    bool wait(QTcpSocket * socket, int length);

private: // Variables
    TestServer * _server;

    // NOTE: The parent of our sockets.
    QObject * _parent;

    QTemporaryDir _dir;

    TestPlayerBackend * _backend;

    WHookTorrent * _hook;

    QString _source;
    QString _path;

    QByteArray _data;

    QByteArray _request;
    QByteArray _header;
    QByteArray _content;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

WTorrent * TestHookTorrent::torrent()
{
    WTorrentReply * reply = _hook->findChild<WTorrentReply *>();

    if (reply) return reply->torrent();
    else       return NULL;
}

void TestHookTorrent::add(const QString & path)
{
    WTorrentEventAdd event(QStringList(path), HOOK_SIZE);

    QCoreApplication::sendEvent(torrent(), &event);
}

void TestHookTorrent::buffer(qint64 bytes)
{
    WTorrentEventBuffer event(bytes, bytes);

    QCoreApplication::sendEvent(torrent(), &event);
}

void TestHookTorrent::start()
{
    _hook->loadSource(_source);

    _hook->play();

    add(_path);

    buffer(1000);

    // NOTE: The backend has its first frame.
    _backend->setStateLoad(WAbstractBackend::StateLoadDefault);

    _backend->text();
}

QTcpSocket * TestHookTorrent::request(const QByteArray & range)
{
    _request = "GET / HTTP/1.1\r\n" + range + "\r\n";

    _header .clear();
    _content.clear();

    QTcpSocket * socket = new QTcpSocket(_parent);

    send(socket);

    return socket;
}

void TestHookTorrent::send(QTcpSocket * socket)
{
    socket->connectToHost("127.0.0.1", QUrl(_backend->source()).port());

    socket->write(_request);
}

bool TestHookTorrent::wait(QTcpSocket * socket, int length)
{
    return QTest::qWaitFor([this, socket, length]()
    {
        _content.append(socket->readAll());

        if (_header.isEmpty())
        {
            int index = _content.indexOf("\r\n\r\n");

            if (index == -1)
            {
                // NOTE: The hook skips us when its thread doesn't have the file yet, so we connect
                //       again like FFmpeg.
                if (socket->state() == QAbstractSocket::UnconnectedState) send(socket);

                return false;
            }

            _header  = _content.left(index);
            _content = _content.mid (index + 4);
        }

        return (_content.length() >= length);
    });
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestHookTorrent::initTestCase()
{
    W_TEST_CONTROLLER(WControllerPlaylist);

    if (WControllerTorrent::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER_1(WControllerTorrent, wControllerFile->pathStorage() + "/torrents");
    }

    for (int i = 0; i < HOOK_SIZE; i++) _data.append(char(i * 7 / 5));

    _path = _dir.filePath("1.mkv");

    QVERIFY(WControllerFile::writeFile(_path, _data));
}

void TestHookTorrent::init()
{
    _server = new TestServer;
    _parent = new QObject;

    _backend = new TestPlayerBackend;

    _hook = new WHookTorrent(_backend);

    _source = _server->url("/a.torrent");
}

void TestHookTorrent::cleanup()
{
    // NOTE: The hook only closes the file when it stops, so we wait for our sockets.
    _hook->stop();

    foreach (QTcpSocket * socket, _parent->findChildren<QTcpSocket *>())
    {
        QTRY_COMPARE(socket->state(), QAbstractSocket::UnconnectedState);
    }

    delete _parent;

    // NOTE: This deletes the hook too.
    delete _backend;

    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestHookTorrent::play()
{
    QVERIFY(_hook->check(_source));

    _hook->loadSource(_source, 10000);

    QCOMPARE(_hook->source(), _source);

    QCOMPARE(_backend->duration(), 10000);

    QVERIFY(torrent() == NULL);

    for (int i = 0; i < 2; i++) _hook->play();

    QCOMPARE(torrent()->url(), _source);

    QVERIFY(torrent()->isStream());

    QVERIFY(_backend->isPlaying());

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadStarting);

    // NOTE: This is loading the torrent.
    QCOMPARE(_backend->progress(), -1.0);

    add(_path);

    QVERIFY(_backend->text().isEmpty());

    buffer(1);

    QString url = _backend->source();

    QVERIFY(url.startsWith("http://127.0.0.1:"));

    QCOMPARE(_backend->text(), "source:" + url + " play");

    QCOMPARE(_backend->progress(), 0.01);

    // NOTE: We need a small part of the file to start, that's 0.1 percent.
    buffer(HOOK_SIZE / 2000);

    QCOMPARE(_backend->progress(), 0.5);

    buffer(HOOK_SIZE / 2);

    QCOMPARE(_backend->progress(), 0.9);

    _backend->setStateLoad(WAbstractBackend::StateLoadBuffering);

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadStarting);

    // NOTE: The backend has its first frame.
    _backend->setStateLoad(WAbstractBackend::StateLoadDefault);

    QVERIFY(_backend->isPlaying());

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadDefault);

    QCOMPARE(_backend->progress(), 1.0);
}

// NOTE: The volume is off until we reach the current time.
void TestHookTorrent::playTime()
{
    _hook->loadSource(_source, 10000, 5000);

    _hook->play();

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadResuming);

    add(_path);

    buffer(1000);

    QCOMPARE(_backend->text(), "source:" + _backend->source() + " volume:0 play");

    QCOMPARE(_backend->currentTime(), 5000);

    _backend->setStateLoad(WAbstractBackend::StateLoadDefault);

    QCOMPARE(_backend->text(), QString("seek:5000"));

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadResuming);

    // NOTE: The seek is done.
    for (int i = 0; i < 2; i++) _backend->setStateLoad(WAbstractBackend::StateLoadDefault);

    QTRY_VERIFY(_backend->calls.count());

    QCOMPARE(_backend->text(), "volume:" + QString::number(_backend->volume()));

    QVERIFY(_backend->isPlaying());
}

void TestHookTorrent::playLoaded()
{
    _hook->loadSource(_source);

    _hook->play();

    add(_path);

    buffer(HOOK_SIZE);

    QCOMPARE(_backend->text(), "source:" + _backend->source() + " play");

    QCOMPARE(_backend->progress(), 1.0);

    // NOTE: We are already playing, so the backend can load.
    _backend->setStateLoad(WAbstractBackend::StateLoadBuffering);

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadBuffering);
}

// NOTE: The file is not on the disk yet.
void TestHookTorrent::playMissing()
{
    _hook->loadSource(_source);

    _hook->play();

    add(_dir.filePath("none.mkv"));

    buffer(1000);

    QVERIFY(_backend->text().isEmpty());

    WTorrentEvent event(WTorrent::EventFinished);

    QCoreApplication::sendEvent(torrent(), &event);

    QCOMPARE(_backend->text(), "source:" + _backend->source() + " play");
}

void TestHookTorrent::playAudio()
{
    QString path = _dir.filePath("1.mp3");

    QVERIFY(WControllerFile::writeFile(path, _data));

    _hook->loadSource(_source);

    _hook->play();

    add(path);

    buffer(1000);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputAudio);
}

//-------------------------------------------------------------------------------------------------

void TestHookTorrent::error()
{
    start();

    WTorrentEventValue event(WTorrent::EventError, "failed");

    QCoreApplication::sendEvent(torrent(), &event);

    QVERIFY(_backend->isStopped());

    QCOMPARE(_backend->text(), QString("source:"));

    QCOMPARE(_backend->progress(), 0.0);

    // NOTE: The reply is deleted later.
    QTRY_VERIFY(torrent() == NULL);
}

void TestHookTorrent::errorLoading()
{
    _hook->loadSource(_source);

    _hook->play();

    add(_dir.filePath("none.mkv"));

    WTorrentEventValue event(WTorrent::EventError, "failed");

    QCoreApplication::sendEvent(torrent(), &event);

    QVERIFY(_backend->isStopped());

    QVERIFY(_backend->text().isEmpty());

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadDefault);
}

// NOTE: We don't get the torrent file.
void TestHookTorrent::errorServer()
{
    _server->add("/a.torrent", QByteArray(), "Content-Type: text/plain", "404 Not Found");

    _hook->loadSource(_source);

    _hook->play();

    QTRY_VERIFY(_backend->isStopped());

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadDefault);

    QCOMPARE(_backend->progress(), 0.0);

    // NOTE: We can play again.
    _hook->play();

    QVERIFY(_backend->isPlaying());
}

//-------------------------------------------------------------------------------------------------

void TestHookTorrent::pause()
{
    start();

    for (int i = 0; i < 2; i++) _hook->pause();

    QVERIFY(_backend->isPaused());

    QVERIFY(torrent());

    for (int i = 0; i < 2; i++) _hook->play();

    QVERIFY(_backend->isPlaying());

    QCOMPARE(_backend->text(), QString("pause play"));
}

// NOTE: There is nothing to pause, so we stop.
void TestHookTorrent::pauseLoading()
{
    _hook->loadSource(_source);

    _hook->play();

    _hook->pause();

    QVERIFY(_backend->isStopped());

    QVERIFY(torrent() == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestHookTorrent::stop()
{
    start();

    for (int i = 0; i < 2; i++) _hook->stop();

    QVERIFY(_backend->isStopped());

    QVERIFY(torrent() == NULL);

    QCOMPARE(_backend->text(), QString("source:"));

    QCOMPARE(_hook->source(), _source);

    QSignalSpy spy(_hook, SIGNAL(sourceChanged()));

    for (int i = 0; i < 2; i++) _hook->clear();

    QVERIFY(_hook->source().isEmpty());

    QCOMPARE(spy.count(), 1);
}

// NOTE: The backend stops when it can't play the file.
void TestHookTorrent::stopBackend()
{
    start();

    _backend->setState(WAbstractBackend::StateStopped);

    QVERIFY(_backend->isStopped());

    QVERIFY(torrent() == NULL);
}

// NOTE: The controller deletes the torrent that we are playing.
void TestHookTorrent::stopClear()
{
    start();

    wControllerTorrent->clearTorrents();

    QVERIFY(_backend->isStopped());

    QCOMPARE(_backend->text(), QString("source:"));

    _hook->play();

    QCOMPARE(_backend->progress(), -1.0);

    wControllerTorrent->clearTorrents();

    QVERIFY(_backend->isStopped());

    QCOMPARE(_backend->progress(), 0.0);
}

//-------------------------------------------------------------------------------------------------

void TestHookTorrent::replay()
{
    _hook->loadSource(_source);

    _hook->replay();

    WTorrent * torrent = this->torrent();

    QVERIFY(torrent);

    QVERIFY(_backend->isPlaying());

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadStarting);

    _hook->replay();

    QCOMPARE(this->torrent(), torrent);
}

void TestHookTorrent::seek()
{
    _hook->loadSource(_source, 10000);

    _hook->play();

    // NOTE: We go there once we start.
    _hook->seek(2000);

    QCOMPARE(_backend->currentTime(), 2000);

    add(_path);

    buffer(1000);

    _backend->setStateLoad(WAbstractBackend::StateLoadDefault);

    QVERIFY(_backend->text().endsWith("seek:2000"));

    for (int i = 0; i < 2; i++) _backend->setStateLoad(WAbstractBackend::StateLoadDefault);

    QTRY_VERIFY(_backend->calls.count());

    _backend->text();

    _hook->seek(3000);

    QCOMPARE(_backend->text(), QString("seek:3000"));
}

//-------------------------------------------------------------------------------------------------

void TestHookTorrent::loadSource()
{
    QSignalSpy spy(_hook, SIGNAL(sourceChanged()));

    for (int i = 0; i < 2; i++) _hook->loadSource(_source, 10000, 1000 + i);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->duration   (), 10000);
    QCOMPARE(_backend->currentTime(), 1001);

    _hook->play();

    // NOTE: This plays the new source.
    _hook->loadSource(_server->url("/b.torrent"));

    QCOMPARE(torrent()->url(), _server->url("/b.torrent"));

    QVERIFY(_backend->isPlaying());

    QCOMPARE(spy.count(), 2);
}

void TestHookTorrent::loadSourceStarting()
{
    _hook->loadSource(_source);

    _hook->play();

    add(_path);

    buffer(1000);

    _backend->text();

    _hook->loadSource(_source, 10000, 1000);

    QCOMPARE(_backend->text(), QString("volume:0"));

    // FIXME: Our own filter ignores the change.
    QEXPECT_FAIL("", "The state is still starting", Continue);

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadResuming);

    _hook->loadSource(_source, 10000);

    QCOMPARE(_backend->text(), "volume:" + QString::number(_backend->volume()));

    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadStarting);
}

void TestHookTorrent::loadSourcePlaying()
{
    start();

    _hook->loadSource(_source, 10000, 1000);

    QCOMPARE(_backend->text(), QString("seek:1000"));

    _hook->loadSource(_server->url("/b.torrent"), 10000);

    QCOMPARE(_backend->text(), QString("source:"));

    QVERIFY(_backend->isPlaying());

    QCOMPARE(torrent()->url(), _server->url("/b.torrent"));
}

void TestHookTorrent::loadSourcePaused()
{
    start();

    _hook->pause();

    _hook->loadSource(_source, 10000, 1000);

    QVERIFY(_backend->isStopped());

    QCOMPARE(_backend->currentTime(), 1000);

    _hook->clear();

    start();

    _hook->pause();

    _hook->loadSource(_server->url("/b.torrent"));

    QVERIFY(_backend->isStopped());

    QVERIFY(torrent() == NULL);

    QCOMPARE(_hook->source(), _server->url("/b.torrent"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: The backend reads the file while we get it.
void TestHookTorrent::read()
{
    start();

    QTcpSocket * socket = request();

    QVERIFY(wait(socket, 0));

    QCOMPARE(_header, QByteArray("HTTP/1.1 206 Partial Content\r\n"
                                 "Accept-Ranges: bytes\r\n"
                                 "Content-Length: 200000\r\n"
                                 "Content-Range: bytes 0-199999/200000\r\n"
                                 "Connection: close"));

    buffer(HOOK_SIZE / 2);

    QVERIFY(wait(socket, HOOK_SIZE / 2 - HOOK_BUFFER));

    QCOMPARE(_content.length(), HOOK_SIZE / 2 - HOOK_BUFFER);

    buffer(HOOK_SIZE);

    QVERIFY(wait(socket, HOOK_SIZE));

    QVERIFY(_content == _data);
}

void TestHookTorrent::readRange_data()
{
    QTest::addColumn<int>       ("position");
    QTest::addColumn<QByteArray>("range");

    QTest::newRow("begin")  <<      0 << QByteArray("0-199999/200000");
    QTest::newRow("middle") <<   1000 << QByteArray("1000-199999/200000");
    QTest::newRow("last")   << 199999 << QByteArray("199999-199999/200000");

    // NOTE: VLC does this one.
    QTest::newRow("end") << HOOK_SIZE << QByteArray("200000-200000/200000");
}

void TestHookTorrent::readRange()
{
    QFETCH(int,        position);
    QFETCH(QByteArray, range);

    start();

    buffer(HOOK_SIZE);

    QTcpSocket * socket = request("Range: bytes=" + QByteArray::number(position) + "-\r\n");

    QVERIFY(wait(socket, HOOK_SIZE - position));

    QVERIFY(_header.contains("Content-Length: " + QByteArray::number(HOOK_SIZE - position)));

    QVERIFY(_header.contains("Content-Range: bytes " + range));

    QVERIFY(_content == _data.mid(position));
}

// NOTE: We don't have this part of the file yet.
void TestHookTorrent::readSeek()
{
    start();

    QTcpSocket * socket = request("Range: bytes=150000-\r\n");

    QVERIFY(wait(socket, 0));

    QTest::qWait(20);

    // NOTE: This is the buffer of the former position.
    buffer(2000);

    QTest::qWait(20);

    QVERIFY(_content.isEmpty());

    QVERIFY(socket->bytesAvailable() == 0);

    WTorrentEventSeek event(HOOK_SIZE, HOOK_SIZE);

    QCoreApplication::sendEvent(torrent(), &event);

    QVERIFY(wait(socket, HOOK_SIZE - 150000));

    QVERIFY(_content == _data.mid(150000));
}

// NOTE: We only have one connection.
void TestHookTorrent::readAgain()
{
    start();

    QTcpSocket * socketA = request();

    QVERIFY(wait(socketA, 0));

    QTcpSocket * socketB = request();

    QVERIFY(wait(socketB, 0));

    QTRY_COMPARE(socketA->state(), QAbstractSocket::UnconnectedState);

    buffer(HOOK_SIZE);

    QVERIFY(wait(socketB, HOOK_SIZE));

    QVERIFY(_content == _data);
}

void TestHookTorrent::readClosed()
{
    start();

    QTcpSocket * socket = request();

    QVERIFY(wait(socket, 0));

    delete socket;

    socket = request();

    QVERIFY(wait(socket, 0));

    buffer(HOOK_SIZE);

    QVERIFY(wait(socket, HOOK_SIZE));

    QVERIFY(_content == _data);
}

void TestHookTorrent::readStop()
{
    start();

    QUrl url(_backend->source());

    QTcpSocket * socket = request();

    QVERIFY(wait(socket, 0));

    _hook->stop();

    QTRY_COMPARE(socket->state(), QAbstractSocket::UnconnectedState);

    // NOTE: The hook has no file.
    socket->connectToHost("127.0.0.1", url.port());

    QVERIFY(socket->waitForConnected());

    QTRY_COMPARE(socket->state(), QAbstractSocket::UnconnectedState);
}

W_TEST(TestHookTorrent)

#include "TestHookTorrent.moc"
