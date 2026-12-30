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
#include <WFfmpegRelay>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include <TestVideo.h>

#ifndef SK_NO_FFMPEGRELAY

//-------------------------------------------------------------------------------------------------
// TestFfmpegRelay
//-------------------------------------------------------------------------------------------------

class TestFfmpegRelay : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void copy     ();
    void transcode();

    void size_data();
    void size     ();

    void rate();

    void startAt    ();
    void startAtCopy();
    void startAgain ();

    void tracks   ();
    void setTracks();

    void output_data();
    void output     ();

    void audio       ();
    void audioInvalid();

    void image();
    void loop ();

    void error_data();
    void error     ();

    void options();
    void proxy  ();
    void quality();

    void request ();
    void subtitle();
    void clients ();

    void getFrame();

    void stop();

private: // Functions
    QString url(const QString & name) const;

    // NOTE: This waits for the stream and returns its type, its start and its duration.
    QString start(int at = 0);

    QTcpSocket * open(const QString & url, const QByteArray & method = "GET");

    QByteArray read(QTcpSocket * socket);

    QByteArray get(const QString & url, const QByteArray & method = "GET");

    // NOTE: This returns the streams that we get (see readVideo).
    QStringList streams();

private: // Variables
    QTemporaryDir _dir;

    TestServer   * _server;
    WFfmpegRelay * _relay;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestFfmpegRelay::url(const QString & name) const
{
    return WControllerFile::fileUrl(_dir.path() + '/' + name);
}

QString TestFfmpegRelay::start(int at)
{
    QSignalSpy spy     (_relay, SIGNAL(ready(const QString &, int, int)));
    QSignalSpy spyError(_relay, SIGNAL(error()));

    _relay->start(at);

    for (int i = 0; i < 1000 && spy.isEmpty() && spyError.isEmpty(); i++)
    {
        QTest::qWait(5);
    }

    if (spy.isEmpty()) return "error";

    const QList<QVariant> & values = spy.first();

    return values.at(0).toString() + ' ' + values.at(1).toString()
                                   + ' ' + values.at(2).toString();
}

QTcpSocket * TestFfmpegRelay::open(const QString & url, const QByteArray & method)
{
    QUrl source(url);

    QTcpSocket * socket = new QTcpSocket(_server);

    socket->connectToHost(source.host(), source.port());

    socket->write(method + ' ' + source.path().toUtf8() + " HTTP/1.1\r\n\r\n");

    return socket;
}

QByteArray TestFfmpegRelay::read(QTcpSocket * socket)
{
    for (int i = 0; i < 1000 && socket->state() != QAbstractSocket::UnconnectedState; i++)
    {
        QTest::qWait(5);
    }

    return socket->readAll();
}

QByteArray TestFfmpegRelay::get(const QString & url, const QByteArray & method)
{
    return read(open(url, method));
}

QStringList TestFfmpegRelay::streams()
{
    QByteArray data = get(_relay->url(QHostAddress::LocalHost));

    QString path = _dir.path() + "/result";

    WControllerFile::writeFile(path, data.mid(data.indexOf("\r\n\r\n") + 4));

    return readVideo(path);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    QString path = _dir.path();

    TestVideo video;

    QVERIFY(createVideo(path + "/a.mkv", video));

    video.audios = 2;

    QVERIFY(createVideo(path + "/tracks.mkv", video));

    video.audios = 0;

    QVERIFY(createVideo(path + "/video.mkv", video));

    video.codec = QByteArray();

    video.audios = 1;

    QVERIFY(createVideo(path + "/audio.mkv", video));

    QVERIFY(WControllerFile::writeFile(path + "/invalid.mkv", QByteArray(1000, 'a')));
}

void TestFfmpegRelay::init()
{
    _server = new TestServer;

    _relay = new WFfmpegRelay;

    // NOTE: The device plays the codecs of our videos, it takes longer to transcode them.
    _relay->setCodecs(QStringList() << "mpeg4" << "aac" << "mpeg2video");
}

void TestFfmpegRelay::cleanup()
{
    delete _relay;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::copy()
{
    _relay->setSource(url("a.mkv"));

    QString result = start();

    QVERIFY2(result.startsWith("video/x-matroska 0 20"), result.C_STR);

    QCOMPARE(streams(), QStringList() << "mpeg4 64x48 0-9 50" << "aac 48000");

    _relay->setTranscode(true, false);

    start();

    QCOMPARE(streams(), QStringList() << "h264 64x48 0-9 50" << "aac 48000");

    _relay->setTranscode(false, true);

    start();

    QCOMPARE(streams(), QStringList() << "mpeg4 64x48 0-9 50" << "aac 48000");
}

void TestFfmpegRelay::transcode()
{
    _relay->setCodecs(QStringList());

    _relay->setSource(url("a.mkv"));

    QString result = start();

    QVERIFY2(result.startsWith("video/x-matroska 0 20"), result.C_STR);

    QCOMPARE(streams(), QStringList() << "h264 64x48 0-9 50" << "aac 48000");
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::size_data()
{
    QTest::addColumn<int>    ("width");
    QTest::addColumn<int>    ("height");
    QTest::addColumn<QString>("result");

    QTest::newRow("even")   << 322  << 242  << "322x242";
    QTest::newRow("height") << 320  << 1200 << "288x1080";
    QTest::newRow("width")  << 2400 << 160  << "1920x128";
}

// NOTE: The video fits in 1080p.
void TestFfmpegRelay::size()
{
    QFETCH(int,     width);
    QFETCH(int,     height);
    QFETCH(QString, result);

    TestVideo video;

    video.width  = width;
    video.height = height;

    video.count  = 2;
    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/size.mkv", video));

    _relay->setCodecs(QStringList());

    _relay->setSource(url("size.mkv"));

    start();

    QCOMPARE(streams(), QStringList("h264 " + result + " 0-0 2"));
}

// NOTE: We keep 30 frames per second at most.
void TestFfmpegRelay::rate()
{
    TestVideo video;

    video.rate = 50;

    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/rate.mkv", video));

    _relay->setCodecs(QStringList());

    _relay->setSource(url("rate.mkv"));

    start();

    QCOMPARE(streams(), QStringList("h264 64x48 0-9 25"));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::startAt()
{
    _relay->setCodecs(QStringList());

    _relay->setSource(url("video.mkv"));

    QCOMPARE(start(1200), QString("video/x-matroska 1200 800"));

    QCOMPARE(streams(), QStringList("h264 64x48 6-9 20"));
}

// NOTE: Without a transcode we start on a keyframe.
void TestFfmpegRelay::startAtCopy()
{
    _relay->setSource(url("video.mkv"), url("audio.mkv"));

    QCOMPARE(start(1200), QString("video/x-matroska 1000 1000"));

    QCOMPARE(streams(), QStringList() << "mpeg4 64x48 5-9 25" << "aac 48000");
}

void TestFfmpegRelay::startAgain()
{
    _relay->setSource(url("video.mkv"));

    start();

    QString url = _relay->url(QHostAddress::LocalHost);

    QCOMPARE(start(1000), QString("video/x-matroska 1000 1000"));

    // NOTE: Each stream has its own url.
    QVERIFY(_relay->url(QHostAddress::LocalHost) != url);

    QVERIFY(get(url).startsWith("HTTP/1.0 404"));

    QCOMPARE(streams(), QStringList("mpeg4 64x48 5-9 25"));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::tracks()
{
    QList<WBackendTrack> tracks;

    int trackVideo = -1;
    int trackAudio = -1;

    qreal frameRate = 0;

    connect(_relay, &WFfmpegRelay::tracks, _server,
            [&](const QList<WBackendTrack> & list, int idVideo, int idAudio, qreal rate)
    {
        tracks = list;

        trackVideo = idVideo;
        trackAudio = idAudio;

        frameRate = rate;
    });

    _relay->setSource(url("tracks.mkv"));

    start();

    QCOMPARE(tracks.count(), 3);

    QCOMPARE(tracks.at(0).type, WAbstractBackend::TrackVideo);
    QCOMPARE(tracks.at(1).type, WAbstractBackend::TrackAudio);

    QCOMPARE(tracks.at(0).name, QString("Track 1"));
    QCOMPARE(tracks.at(1).name, QString("eng"));
    QCOMPARE(tracks.at(2).name, QString("Second"));

    QCOMPARE(tracks.at(2).id, 2);

    QCOMPARE(trackVideo, 0);
    QCOMPARE(trackAudio, 1);

    QCOMPARE(frameRate, 25.0);

    QCOMPARE(_relay->setTracks(-1, 2), true);
    QCOMPARE(_relay->setTracks(-1, 2), false);

    start();

    QCOMPARE(trackAudio, 2);
}

// NOTE: The tracks are for the current source.
void TestFfmpegRelay::setTracks()
{
    _relay->setSource(url("tracks.mkv"));

    QCOMPARE(_relay->setTracks(0, 2), true);

    _relay->setSource(url("tracks.mkv"));

    QCOMPARE(_relay->setTracks(0, 2), false);

    _relay->setSource(url("a.mkv"));

    QCOMPARE(_relay->setTracks(0, 2), true);

    // NOTE: This source has a single audio.
    start();

    QCOMPARE(streams(), QStringList() << "mpeg4 64x48 0-9 50" << "aac 48000");
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::output_data()
{
    QTest::addColumn<int>        ("output");
    QTest::addColumn<QString>    ("audio");
    QTest::addColumn<QString>    ("type");
    QTest::addColumn<QStringList>("result");

    QTest::newRow("video") << int(WAbstractBackend::OutputVideo) << QString()
                           << "video" << QStringList("mpeg4 64x48 0-9 50");

    QTest::newRow("audio") << int(WAbstractBackend::OutputAudio) << QString()
                           << "audio" << QStringList("aac 48000");

    QTest::newRow("audio source") << int(WAbstractBackend::OutputAudio) << "audio.mkv"
                                  << "audio" << QStringList("aac 48000");
}

void TestFfmpegRelay::output()
{
    QFETCH(int,         output);
    QFETCH(QString,     audio);
    QFETCH(QString,     type);
    QFETCH(QStringList, result);

    if (audio.isEmpty() == false) audio = url(audio);

    _relay->setOutput(static_cast<WAbstractBackend::Output> (output));

    _relay->setSource(url("a.mkv"), audio);

    QVERIFY(start().startsWith(type + "/x-matroska "));

    QCOMPARE(streams(), result);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::audio()
{
    _relay->setSource(url("video.mkv"), url("audio.mkv"));

    QCOMPARE(start(), QString("video/x-matroska 0 2000"));

    QCOMPARE(streams(), QStringList() << "mpeg4 64x48 0-9 50" << "aac 48000");
}

// NOTE: The video plays alone.
void TestFfmpegRelay::audioInvalid()
{
    _relay->setSource(url("video.mkv"), url("none.mkv"));

    QCOMPARE(start(), QString("video/x-matroska 0 2000"));

    QCOMPARE(streams(), QStringList("mpeg4 64x48 0-9 50"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: An image goes as it is.
void TestFfmpegRelay::image()
{
    QByteArray data("image");

    _server->add("/a.png", data);

    _relay->setSource(_server->url("/a.png"));

    QCOMPARE(start(), QString("image/png 0 -1"));

    QByteArray reply = get(_relay->url(QHostAddress::LocalHost));

    QVERIFY(reply.contains("Content-Type: image/png"));

    QVERIFY(reply.endsWith("\r\n\r\nimage"));

    _relay->setSource(url("none.png"));

    QCOMPARE(start(), QString("error"));
}

// NOTE: The video plays again until we stop it.
void TestFfmpegRelay::loop()
{
    _relay->setSource(url("a.mkv"), QString(), QStringList(), true);

    QCOMPARE(start(), QString("video/x-matroska 0 -1"));

    QTcpSocket * socket = open(_relay->url(QHostAddress::LocalHost));

    // NOTE: The keyframe at 3 seconds is the one at 1 second of the second time.
    int gray = -1;

    for (int i = 0; i < 1000 && gray != 5; i++)
    {
        QTest::qWait(5);

        QImage image = _relay->getFrameGray(3100);

        if (image.isNull() == false) gray = getGray(image.constBits()[0]);
    }

    QCOMPARE(gray, 5);

    QTRY_COMPARE(socket->state(), QAbstractSocket::ConnectedState);

    _relay->stop();

    QTRY_COMPARE(socket->state(), QAbstractSocket::UnconnectedState);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::error_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>    ("output");

    QTest::newRow("empty")    << ""            << int(WAbstractBackend::OutputMedia);
    QTest::newRow("none")     << "none.mkv"    << int(WAbstractBackend::OutputMedia);
    QTest::newRow("invalid")  << "invalid.mkv" << int(WAbstractBackend::OutputMedia);
    QTest::newRow("no audio") << "video.mkv"   << int(WAbstractBackend::OutputAudio);
    QTest::newRow("no video") << "audio.mkv"   << int(WAbstractBackend::OutputVideo);
}

void TestFfmpegRelay::error()
{
    QFETCH(QString, name);
    QFETCH(int,     output);

    _relay->setOutput(static_cast<WAbstractBackend::Output> (output));

    if (name.isEmpty())
    {
         _relay->setSource(QString());
    }
    else _relay->setSource(url(name));

    QCOMPARE(start(), QString("error"));

    // NOTE: We can play another one.
    _relay->setOutput(WAbstractBackend::OutputMedia);

    _relay->setSource(url("video.mkv"));

    QCOMPARE(start(), QString("video/x-matroska 0 2000"));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::options()
{
    _server->add("/a.mkv", WControllerFile::readFile(_dir.path() + "/video.mkv"));

    _relay->setSource(_server->url("/a.mkv"), QString(),
                      QStringList() << "header=X-Test: a" << "other=b");

    QCOMPARE(start(), QString("video/x-matroska 0 2000"));

    QVERIFY(_server->requests.first().contains("X-Test: a\r\n"));

    QVERIFY(_server->requests.first().contains("other") == false);
}

void TestFfmpegRelay::proxy()
{
    _server->add("/a.mkv", WControllerFile::readFile(_dir.path() + "/video.mkv"));

    _relay->setProxy("127.0.0.1:" + QString::number(_server->serverPort()));

    _relay->setSource("http://a.invalid/a.mkv");

    QCOMPARE(start(), QString("video/x-matroska 0 2000"));

    QVERIFY(_server->requests.first().startsWith("GET http://a.invalid"));

    int count = _server->requests.count();

    _relay->clearProxy();

    _relay->start();

    QTest::qWait(50);

    QCOMPARE(_server->requests.count(), count);
}

// NOTE: The variants of an HLS list are for the quality.
void TestFfmpegRelay::quality()
{
    TestVideo video;

    video.codec = "mpeg2video";

    video.count  = 10;
    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/a.ts", video));

    video.width  = 128;
    video.height = 96;

    QVERIFY(createVideo(_dir.path() + "/b.ts", video));

    foreach (const QString & name, QStringList() << "a" << "b")
    {
        QVERIFY(WControllerFile::writeFile(_dir.path() + '/' + name + ".m3u8",
                                           "#EXTM3U\n"
                                           "#EXT-X-TARGETDURATION:1\n"
                                           "#EXTINF:0.4,\n" + name.toUtf8() + ".ts\n"
                                           "#EXT-X-ENDLIST\n"));
    }

    QVERIFY(WControllerFile::writeFile(_dir.path() + "/list.m3u8",
                                       "#EXTM3U\n"
                                       "#EXT-X-STREAM-INF:BANDWIDTH=1000,RESOLUTION=64x48\n"
                                       "a.m3u8\n"
                                       "#EXT-X-STREAM-INF:BANDWIDTH=2000,RESOLUTION=128x96\n"
                                       "b.m3u8\n"));

    _relay->setSource(url("list.m3u8"));

    // NOTE: We don't know the variants yet.
    QCOMPARE(_relay->setQuality(0), false);

    QVERIFY(start().startsWith("video/x-matroska"));

    QCOMPARE(streams(), QStringList("mpeg2video 128x96 0-1 10"));

    QCOMPARE(_relay->setQuality(48), true);

    QVERIFY(start().startsWith("video/x-matroska"));

    QCOMPARE(streams(), QStringList("mpeg2video 64x48 0-1 10"));

    _relay->setSource(url("video.mkv"));

    QCOMPARE(_relay->setQuality(0), false);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::request()
{
    _relay->setSource(url("video.mkv"));

    start();

    QString url = _relay->url(QHostAddress::LocalHost);

    QVERIFY(url.startsWith("http://127.0.0.1:"));

    QByteArray reply = get(url, "HEAD");

    QVERIFY(reply.startsWith("HTTP/1.0 200 OK\r\n"));

    QVERIFY(reply.contains("Content-Type: video/x-matroska\r\n"));

    QVERIFY(reply.endsWith("\r\n\r\n"));

    // NOTE: Without the token there is nothing.
    QVERIFY(get(QUrl(url).resolved(QUrl("/1")).toString()).startsWith("HTTP/1.0 404"));

    QCOMPARE(streams(), QStringList("mpeg4 64x48 0-9 50"));
}

void TestFfmpegRelay::subtitle()
{
    _relay->setSource(url("video.mkv"));

    start();

    QString url = _relay->urlSubtitle(QHostAddress::LocalHost);

    QCOMPARE(url, _relay->url(QHostAddress::LocalHost) + ".vtt");

    QVERIFY(get(url).startsWith("HTTP/1.0 404"));

    _relay->setSubtitle("WEBVTT");

    QByteArray reply = get(url);

    QVERIFY(reply.contains("Content-Type: text/vtt\r\n"));

    QVERIFY(reply.endsWith("\r\n\r\nWEBVTT"));

    QVERIFY(get(url, "HEAD").endsWith("\r\n\r\n"));
}

// NOTE: Each client gets the stream from its start.
void TestFfmpegRelay::clients()
{
    _relay->setSource(url("video.mkv"));

    start();

    QStringList list = streams();

    QCOMPARE(list, QStringList("mpeg4 64x48 0-9 50"));

    QCOMPARE(streams(), list);
}

//-------------------------------------------------------------------------------------------------

// NOTE: This gives the keyframe before the time.
void TestFfmpegRelay::getFrame()
{
    QVERIFY(_relay->getFrame    (0).isNull());
    QVERIFY(_relay->getFrameGray(0).isNull());

    _relay->setSource(url("video.mkv"));

    start();

    QCOMPARE(streams().count(), 1);

    QImage image = _relay->getFrameGray(1500);

    QCOMPARE(image.size(), QSize(64, 48));

    QCOMPARE(getGray(image.constBits()[0]), 5);

    QCOMPARE(getGray(_relay->getFrameGray(900).constBits()[0]), 0);

    // NOTE: The luma goes from 16 to 235.
    int gray = qRound((getLuma(5) - 16) * 255 / 219.0);

    image = _relay->getFrame(1500);

    QCOMPARE(image.size(), QSize(64, 48));

    QVERIFY(qAbs(qRed (image.pixel(10, 10)) - gray) < 5);
    QVERIFY(qAbs(qBlue(image.pixel(10, 10)) - gray) < 5);

    _relay->stop();

    QVERIFY(_relay->getFrame(0).isNull());
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegRelay::stop()
{
    _relay->stop();

    _relay->setSource(url("video.mkv"));

    start();

    QString url = _relay->url(QHostAddress::LocalHost);

    _relay->stop();

    QVERIFY(get(url).startsWith("HTTP/1.0 404"));

    // NOTE: The events of a stream that we stop never come.
    QSignalSpy spy(_relay, SIGNAL(ready(const QString &, int, int)));

    _relay->start();
    _relay->stop ();

    QTest::qWait(50);

    QCOMPARE(spy.count(), 0);
}

W_TEST(TestFfmpegRelay)
#include "TestFfmpegRelay.moc"

#endif // SK_NO_FFMPEGRELAY
