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
#include <WControllerFile>
#include <WControllerPlaylist>
#include <WFfmpegPlayer>

// Test includes
#include <Test.h>
#include <TestPlayerBackend.h>
#include <TestServer.h>
#include <TestVideo.h>

#ifndef SK_NO_FFMPEGPLAYER

// Qt includes
#include <QAudioDevice>
#include <QMediaDevices>

//-------------------------------------------------------------------------------------------------
// TestScreen
//-------------------------------------------------------------------------------------------------

// NOTE: This backend stores the events and the frames of the player.
class TestScreen : public TestPlayerBackend
{
public:
    TestScreen()
    {
        trackVideo = -1;
        trackAudio = -1;

        frameRate = 0;

        length = -1;
    }

public: // Interface
    int count()
    {
        QMutexLocker locker(&mutex);

        return grays.count();
    }

    // NOTE: The gray on screen, -1 without a frame.
    int gray()
    {
        QMutexLocker locker(&mutex);

        return (grays.isEmpty()) ? -1 : grays.last();
    }

    // NOTE: The last time, -1 without one.
    int time() const
    {
        return (times.isEmpty()) ? -1 : times.last();
    }

    void clear()
    {
        QMutexLocker locker(&mutex);

        events.clear();
        times .clear();
        grays .clear();
    }

public: // Static functions
    static bool setup(void * data, int * width, int * height, int * pitches, int * lines)
    {
        TestScreen * screen = static_cast<TestScreen *> (data);

        screen->size = QSize(*width, *height);

        for (int i = 0; i < 3; i++)
        {
            pitches[i] = *width;
            lines  [i] = *height;

            screen->planes[i].resize(*width * *height);
        }

        return true;
    }

    static void lock(void * data, uchar ** planes)
    {
        TestScreen * screen = static_cast<TestScreen *> (data);

        for (int i = 0; i < 3; i++)
        {
            planes[i] = reinterpret_cast<uchar *> (screen->planes[i].data());
        }
    }

    static void unlock(void * data)
    {
        TestScreen * screen = static_cast<TestScreen *> (data);

        QMutexLocker locker(&(screen->mutex));

        screen->grays.append(getGray(uchar(screen->planes[0].at(0))));
    }

protected: // Events
    /* virtual */ bool event(QEvent * event)
    {
        int type = event->type();

        if (type < WFfmpegPlayer::EventPlaying || type > WFfmpegPlayer::EventDelete)
        {
            return TestPlayerBackend::event(event);
        }

        WFfmpegPlayerEvent * eventPlayer = static_cast<WFfmpegPlayerEvent *> (event);

        if      (type == WFfmpegPlayer::EventPlaying)    events.append("playing");
        else if (type == WFfmpegPlayer::EventEndReached) events.append("end");
        else if (type == WFfmpegPlayer::EventError)      events.append("error");
        else if (type == WFfmpegPlayer::EventDelete)     events.append("delete");
        else if (type == WFfmpegPlayer::EventLengthChanged)
        {
            length = eventPlayer->value.toInt();
        }
        else if (type == WFfmpegPlayer::EventTimeChanged)
        {
            times.append(eventPlayer->value.toInt());
        }
        else if (type == WFfmpegPlayer::EventTracks)
        {
            WFfmpegTracksEvent * eventTracks = static_cast<WFfmpegTracksEvent *> (event);

            tracks = eventTracks->tracks;

            trackVideo = eventTracks->trackVideo;
            trackAudio = eventTracks->trackAudio;

            frameRate = eventTracks->frameRate;
        }

        return true;
    }

public: // Variables
    QStringList events;

    QList<int> times;

    QList<WBackendTrack> tracks;

    int trackVideo;
    int trackAudio;

    qreal frameRate;

    int length;

    // NOTE: The mutex guards the frames, they come from the thread of the player.
    QMutex mutex;

    QByteArray planes[3];

    QList<int> grays;

    QSize size;
};

//-------------------------------------------------------------------------------------------------
// TestFfmpegPlayer
//-------------------------------------------------------------------------------------------------

class TestFfmpegPlayer : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void play     ();
    void playAt   ();
    void playAgain();
    void playSwap ();

    void pause     ();
    void pauseStart();

    void seek    ();
    void seekKey ();
    void seekLast();
    void seekEnd ();

    void nextFrame();

    void speed();
    void loop ();

    void codecs_data();
    void codecs     ();

    void image   ();
    void imageEnd();

    void audio       ();
    void audioAlone  ();
    void audioSpeed  ();
    void audioInvalid();

    void output_data();
    void output     ();

    void error_data();
    void error     ();

    void tracks ();
    void quality();

    void server ();
    void live   ();
    void options();
    void proxy  ();

    void stop        ();
    void deletePlayer();
    void deleteLater ();

private: // Functions
    QString url(const QString & name) const;

    // NOTE: This plays then stays on the first frame.
    bool load(const QString & url, int at = 0);

    // NOTE: This waits for this event.
    bool wait(const QString & event);

    bool waitGray(int gray);

private: // Variables
    QTemporaryDir _dir;

    TestServer    * _server;
    TestScreen    * _screen;
    WFfmpegPlayer * _player;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestFfmpegPlayer::url(const QString & name) const
{
    return WControllerFile::fileUrl(_dir.path() + '/' + name);
}

bool TestFfmpegPlayer::load(const QString & url, int at)
{
    _player->setSource(url);

    _player->play(at);

    _player->pause();

    // NOTE: The frame comes from the thread of the player, before its events.
    for (int i = 0; i < 1000 && (_screen->count() == 0 || _screen->times.isEmpty()); i++)
    {
        QTest::qWait(5);
    }

    return (_screen->count() == 1);
}

bool TestFfmpegPlayer::wait(const QString & event)
{
    for (int i = 0; i < 1000 && _screen->events.contains(event) == false; i++)
    {
        QTest::qWait(5);
    }

    return _screen->events.contains(event);
}

bool TestFfmpegPlayer::waitGray(int gray)
{
    for (int i = 0; i < 1000 && _screen->gray() != gray; i++)
    {
        QTest::qWait(5);
    }

    return (_screen->gray() == gray);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    QString path = _dir.path();

    TestVideo video;

    video.audios = 2;

    QVERIFY(createVideo(path + "/tracks.mkv", video));

    video.audios = 0;

    QVERIFY(createVideo(path + "/video.mkv", video));

    video.count = 10;

    QVERIFY(createVideo(path + "/short.mkv", video));

    video.audios = 1;

    QVERIFY(createVideo(path + "/a.mkv", video));

    video.codec = QByteArray();

    QVERIFY(createVideo(path + "/audio.mkv", video));

    QVERIFY(WControllerFile::writeFile(path + "/invalid.mkv", QByteArray(1000, 'a')));

    QImage image(32, 24, QImage::Format_RGB32);

    image.fill(Qt::white);

    QVERIFY(image.save(path + "/a.png"));
}

void TestFfmpegPlayer::init()
{
    _server = new TestServer;
    _screen = new TestScreen;

    _player = new WFfmpegPlayer;

    _player->setBackend(_screen, TestScreen::setup, TestScreen::lock, TestScreen::unlock);
}

void TestFfmpegPlayer::cleanup()
{
    delete _player;
    delete _screen;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::play()
{
    _player->setSource(url("short.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->events, QStringList() << "playing" << "end");

    QCOMPARE(_screen->length, 400);

    QCOMPARE(_screen->frameRate, 25.0);

    QCOMPARE(_screen->size, QSize(64, 48));

    QCOMPARE(_screen->times.first(), 0);

    // NOTE: A slow computer drops frames.
    QVERIFY(_screen->count() > 1 && _screen->count() <= 10);

    QCOMPARE(_screen->grays.first(), 0);
    QCOMPARE(_screen->grays.last (), 1);
}

void TestFfmpegPlayer::playAt()
{
    _player->setSource(url("video.mkv"));

    _player->play(1700);

    QVERIFY(wait("end"));

    QCOMPARE(_screen->times.first(), 1680);

    QCOMPARE(_screen->grays.first(), 8);
    QCOMPARE(_screen->grays.last (), 9);

    QVERIFY(_screen->count() <= 8);
}

void TestFfmpegPlayer::playAgain()
{
    _player->setSpeed(4.0);

    _player->setSource(url("short.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    _screen->clear();

    _player->setSource(url("short.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->grays.first(), 0);
    QCOMPARE(_screen->grays.last (), 1);
}

// NOTE: The frames follow the swaps of the window.
void TestFfmpegPlayer::playSwap()
{
    _player->setSource(url("short.mkv"));

    _player->play();

    for (int i = 0; i < 1000 && _screen->events.contains("end") == false; i++)
    {
        _player->setSwap(QDeadlineTimer::current(Qt::PreciseTimer).deadlineNSecs(), 16666666);

        QTest::qWait(5);
    }

    QCOMPARE(_screen->events, QStringList() << "playing" << "end");

    QCOMPARE(_screen->grays.last(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::pause()
{
    _player->setSource(url("video.mkv"));

    _player->play(800);

    QVERIFY(waitGray(5));

    _player->pause();

    QTest::qWait(50);

    int count = _screen->count();

    int time = _screen->time();

    QVERIFY(time >= 1000 && time < 1200);

    QTest::qWait(100);

    QCOMPARE(_screen->count(), count);

    QCOMPARE(_screen->time(), time);

    _player->play();

    QVERIFY(waitGray(6));
}

// NOTE: A paused player shows its first frame.
void TestFfmpegPlayer::pauseStart()
{
    QVERIFY(load(url("video.mkv")));

    QTest::qWait(100);

    QCOMPARE(_screen->count(), 1);

    QCOMPARE(_screen->gray(), 0);

    QCOMPARE(_screen->times, QList<int>() << 0);

    QCOMPARE(_screen->events, QStringList("playing"));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::seek()
{
    // NOTE: Without a source there is nothing to do.
    _player->seek(1000);

    QVERIFY(load(url("video.mkv")));

    _player->seek(1500);

    QVERIFY(waitGray(7));

    QCOMPARE(_screen->count(), 2);

    QTRY_COMPARE(_screen->time(), 1480);

    _player->seek(0);

    QVERIFY(waitGray(0));

    QTRY_COMPARE(_screen->time(), 0);
}

void TestFfmpegPlayer::seekKey()
{
    QVERIFY(load(url("video.mkv"), 1000));

    QCOMPARE(_screen->gray(), 5);

    QCOMPARE(_screen->times, QList<int>() << 1000);

    // NOTE: A frame that starts within a millisecond counts.
    _player->seek(1199);

    QVERIFY(waitGray(6));
}

// NOTE: Only the last seek counts.
void TestFfmpegPlayer::seekLast()
{
    QVERIFY(load(url("video.mkv")));

    _screen->clear();

    for (int i = 0; i < 10; i++)
    {
        _player->seek(i * 200);
    }

    QVERIFY(waitGray(9));

    QTRY_COMPARE(_screen->time(), 1800);

    QVERIFY(_screen->count() < 10);
}

// NOTE: After the last frame we are at the end.
void TestFfmpegPlayer::seekEnd()
{
    _player->setSource(url("video.mkv"));

    _player->play();

    QVERIFY(waitGray(0));

    _player->seek(5000);

    QVERIFY(wait("end"));

    // NOTE: The player stays there until the next seek.
    _screen->clear();

    _player->seek(1000);
    _player->play();

    QVERIFY(waitGray(6));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::nextFrame()
{
    QVERIFY(load(url("video.mkv"), 1120));

    QCOMPARE(_screen->gray(), 5);

    _player->nextFrame();

    QTRY_COMPARE(_screen->count(), 2);

    QTRY_COMPARE(_screen->time(), 1160);

    QCOMPARE(_screen->gray(), 5);

    _player->nextFrame();

    QTRY_COMPARE(_screen->count(), 3);

    QTRY_COMPARE(_screen->time(), 1200);

    QCOMPARE(_screen->gray(), 6);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::speed()
{
    QVERIFY(load(url("video.mkv")));

    _player->setSpeed(8.0);

    QElapsedTimer timer;

    timer.start();

    _player->play();

    QVERIFY(wait("end"));

    // NOTE: This lasts 2 seconds at the default speed.
    QVERIFY(timer.elapsed() < 1500);

    QCOMPARE(_screen->gray(), 9);
}

void TestFfmpegPlayer::loop()
{
    _player->setSource(url("short.mkv"), QString(), QStringList(), true);

    _player->setSpeed(4.0);

    _player->play();

    // NOTE: The times go back to the start.
    for (int i = 0; i < 1000 && _screen->times.count(0) < 3; i++)
    {
        QTest::qWait(5);
    }

    QVERIFY(_screen->times.count(0) >= 3);

    QCOMPARE(_screen->events, QStringList("playing"));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::codecs_data()
{
    QTest::addColumn<QByteArray>("codec");

    // NOTE: The GPU decodes H264 when it can.
    QTest::newRow("h264")  << QByteArray("libopenh264");
    QTest::newRow("mpeg2") << QByteArray("mpeg2video");
    QTest::newRow("ffv1")  << QByteArray("ffv1");
}

void TestFfmpegPlayer::codecs()
{
    QFETCH(QByteArray, codec);

    TestVideo video;

    video.codec = codec;

    video.width  = 320;
    video.height = 240;

    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/codec.mkv", video));

    QVERIFY(load(url("codec.mkv"), 1500));

    QCOMPARE(_screen->gray(), 7);

    _player->seek(300);

    QVERIFY(waitGray(1));

    QCOMPARE(_screen->size, QSize(320, 240));
}

//-------------------------------------------------------------------------------------------------

// NOTE: An image stays 10 seconds.
void TestFfmpegPlayer::image()
{
    QVERIFY(load(url("a.png")));

    // NOTE: The white in the video range.
    QCOMPARE(_screen->gray(), getGray(235));

    QCOMPARE(_screen->size, QSize(32, 24));

    QTRY_COMPARE(_screen->length, 10000);

    QTRY_COMPARE(_screen->time(), 0);

    _player->seek(5000);

    QTRY_COMPARE(_screen->time(), 5000);

    QTest::qWait(50);

    // NOTE: This only moves the time.
    QCOMPARE(_screen->count(), 1);

    QCOMPARE(_screen->time(), 5000);

    _player->play();

    QTRY_VERIFY(_screen->time() > 5000);
}

void TestFfmpegPlayer::imageEnd()
{
    _player->setSource(url("a.png"));

    _player->play(9900);

    QVERIFY(wait("end"));

    QCOMPARE(_screen->times.first(), 9900);

    QCOMPARE(_screen->count(), 1);

    _player->seek(9950);
    _player->play();

    _screen->clear();

    QVERIFY(wait("end"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: The video plays with its audio, or alone without an audio device.
void TestFfmpegPlayer::audio()
{
    _player->setSource(url("a.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->trackVideo, 0);
    QCOMPARE(_screen->trackAudio, 1);

    QCOMPARE(_screen->grays.first(), 0);
    QCOMPARE(_screen->grays.last (), 1);

    _screen->clear();

    _player->setVolume(50);

    _player->setSource(url("short.mkv"), url("audio.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->tracks.count(), 2);

    QCOMPARE(_screen->grays.last(), 1);
}

void TestFfmpegPlayer::audioAlone()
{
    if (QMediaDevices::defaultAudioOutput().isNull())
    {
        QSKIP("This computer has no audio device");
    }

    _player->setOutput(WAbstractBackend::OutputAudio);

    _player->setSource(url("a.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->count(), 0);

    QCOMPARE(_screen->trackVideo, -1);
    QCOMPARE(_screen->trackAudio,  1);

    QCOMPARE(_screen->times.first(), 0);

    QVERIFY(_screen->time() > 200);

    _screen->clear();

    _player->seek(300);
    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->times.first(), 300);
}

void TestFfmpegPlayer::audioSpeed()
{
    if (QMediaDevices::defaultAudioOutput().isNull())
    {
        QSKIP("This computer has no audio device");
    }

    _player->setOutput(WAbstractBackend::OutputAudio);

    _player->setSpeed(2.0);

    _player->setSource(url("tracks.mkv"));

    _player->play(1000);

    QVERIFY(wait("playing"));

    // NOTE: Another speed applies to the current playback.
    _player->setSpeed(4.0);

    QVERIFY(wait("end"));

    QCOMPARE(_screen->times.first(), 1000);

    QVERIFY(_screen->time() > 1500);
}

// NOTE: The video plays alone.
void TestFfmpegPlayer::audioInvalid()
{
    _player->setSpeed(4.0);

    _player->setSource(url("short.mkv"), url("none.mkv"));

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->trackAudio, -1);

    QCOMPARE(_screen->gray(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::output_data()
{
    QTest::addColumn<int>    ("output");
    QTest::addColumn<QString>("audio");
    QTest::addColumn<int>    ("trackVideo");
    QTest::addColumn<int>    ("trackAudio");

    int media = WAbstractBackend::OutputMedia;
    int video = WAbstractBackend::OutputVideo;
    int audio = WAbstractBackend::OutputAudio;

    QTest::newRow("media") << media << ""          <<  0 <<  1;
    QTest::newRow("video") << video << ""          <<  0 << -1;
    QTest::newRow("audio") << audio << ""          << -1 <<  1;
    QTest::newRow("apart") << audio << "audio.mkv" << -1 <<  0;
}

void TestFfmpegPlayer::output()
{
    QFETCH(int,     output);
    QFETCH(QString, audio);
    QFETCH(int,     trackVideo);
    QFETCH(int,     trackAudio);

    if (audio.isEmpty() == false) audio = url(audio);

    _player->setOutput(static_cast<WAbstractBackend::Output> (output));

    _player->setSource(url("a.mkv"), audio);

    _player->play ();
    _player->pause();

    QVERIFY(wait("playing"));

    QCOMPARE(_screen->trackVideo, trackVideo);
    QCOMPARE(_screen->trackAudio, trackAudio);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::error_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>    ("output");

    QTest::newRow("none")     << "none.mkv"    << int(WAbstractBackend::OutputMedia);
    QTest::newRow("invalid")  << "invalid.mkv" << int(WAbstractBackend::OutputMedia);
    QTest::newRow("no audio") << "short.mkv"   << int(WAbstractBackend::OutputAudio);
    QTest::newRow("no video") << "audio.mkv"   << int(WAbstractBackend::OutputVideo);
}

void TestFfmpegPlayer::error()
{
    QFETCH(QString, name);
    QFETCH(int,     output);

    _player->setOutput(static_cast<WAbstractBackend::Output> (output));

    _player->setSource(url(name));

    _player->play();

    QVERIFY(wait("error"));

    QCOMPARE(_screen->events, QStringList("error"));

    // NOTE: We can play another one.
    _player->setOutput(WAbstractBackend::OutputMedia);

    QVERIFY(load(url("short.mkv")));
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::tracks()
{
    QVERIFY(load(url("tracks.mkv")));

    QCOMPARE(_screen->tracks.count(), 3);

    QCOMPARE(_screen->tracks.at(0).name, QString("Track 1"));
    QCOMPARE(_screen->tracks.at(1).name, QString("eng"));
    QCOMPARE(_screen->tracks.at(2).name, QString("Second"));

    QCOMPARE(_screen->trackAudio, 1);

    QCOMPARE(_player->setTracks(0, 2), true);
    QCOMPARE(_player->setTracks(0, 2), false);

    _screen->clear();

    // NOTE: The tracks stay for the same source.
    QVERIFY(load(url("tracks.mkv")));

    QCOMPARE(_screen->trackAudio, 2);

    _screen->clear();

    QVERIFY(load(url("a.mkv")));

    QCOMPARE(_screen->trackAudio, 1);
}

// NOTE: The variants of an HLS list are for the quality.
void TestFfmpegPlayer::quality()
{
    TestVideo video;

    video.codec = "mpeg2video";

    video.count  = 10;
    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/64.ts", video));

    video.width  = 128;
    video.height = 96;

    QVERIFY(createVideo(_dir.path() + "/128.ts", video));

    QByteArray data("#EXTM3U\n");

    foreach (const QByteArray & name, QList<QByteArray>() << "64" << "128")
    {
        QVERIFY(WControllerFile::writeFile(_dir.path() + '/' + name + ".m3u8",
                                           "#EXTM3U\n"
                                           "#EXT-X-TARGETDURATION:1\n"
                                           "#EXTINF:0.4,\n" + name + ".ts\n"
                                           "#EXT-X-ENDLIST\n"));

        data += "#EXT-X-STREAM-INF:BANDWIDTH=" + name + "\n" + name + ".m3u8\n";
    }

    QVERIFY(WControllerFile::writeFile(_dir.path() + "/list.m3u8", data));

    // NOTE: We don't know the variants yet.
    QCOMPARE(_player->setQuality(48), false);

    QVERIFY(load(url("list.m3u8")));

    QCOMPARE(_screen->size, QSize(64, 48));

    QCOMPARE(_player->setQuality(0), true);

    _screen->clear();

    QVERIFY(load(url("list.m3u8")));

    QCOMPARE(_screen->size, QSize(128, 96));

    _screen->clear();

    QVERIFY(load(url("short.mkv")));

    QCOMPARE(_player->setQuality(48), false);
}

//-------------------------------------------------------------------------------------------------

// NOTE: This server can't seek, so the player keeps the file.
void TestFfmpegPlayer::server()
{
    _server->add("/a.mkv", WControllerFile::readFile(_dir.path() + "/video.mkv"));

    QVERIFY(load(_server->url("/a.mkv")));

    QCOMPARE(_screen->gray(), 0);

    _player->seek(1500);

    QVERIFY(waitGray(7));

    _player->seek(400);

    QVERIFY(waitGray(2));
}

// NOTE: A stream without a length starts from its live point.
void TestFfmpegPlayer::live()
{
    TestVideo video;

    video.codec = "mpeg2video";

    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/live.m2v", video));

    _server->replies.insert("/live.m2v",
                            "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n"
                            + WControllerFile::readFile(_dir.path() + "/live.m2v"));

    QVERIFY(load(_server->url("/live.m2v"), 1500));

    QCOMPARE(_screen->gray(), 0);

    QCOMPARE(_screen->length, -1);
}

void TestFfmpegPlayer::options()
{
    _player->setSpeed(4.0);

    _server->add("/a.mkv", WControllerFile::readFile(_dir.path() + "/short.mkv"));

    _player->setSource(_server->url("/a.mkv"), QString(),
                       QStringList() << "header=X-Test: a" << "other=b");

    _player->play();

    QVERIFY(wait("end"));

    QVERIFY(_server->requests.first().contains("X-Test: a\r\n"));

    QVERIFY(_server->requests.first().contains("other") == false);
}

void TestFfmpegPlayer::proxy()
{
    _server->add("/a.mkv", WControllerFile::readFile(_dir.path() + "/short.mkv"));

    _player->setProxy("127.0.0.1:" + QString::number(_server->serverPort()), "password");

    QVERIFY(load("http://a.invalid/a.mkv"));

    QVERIFY(_server->requests.first().startsWith("GET http://a.invalid"));

    int count = _server->requests.count();

    _player->clearProxy();

    _player->setSource("http://a.invalid/a.mkv");

    _player->play();

    QTest::qWait(50);

    QCOMPARE(_server->requests.count(), count);
}

//-------------------------------------------------------------------------------------------------

void TestFfmpegPlayer::stop()
{
    _player->stop();

    // NOTE: The events of a source that we stop never come.
    _player->setSource(url("short.mkv"));

    _player->play();
    _player->stop();

    QTest::qWait(50);

    QCOMPARE(_screen->events, QStringList());

    // NOTE: We can play it again.
    _screen->clear();

    _player->setSpeed(4.0);

    _player->play();

    QVERIFY(wait("end"));

    QCOMPARE(_screen->grays.first(), 0);
}

void TestFfmpegPlayer::deletePlayer()
{
    _player->setSource(url("short.mkv"));

    _player->play();

    _player->deletePlayer();

    QVERIFY(wait("delete"));

    QCOMPARE(_screen->events, QStringList("delete"));
}

// NOTE: The threads end when we delete the player.
void TestFfmpegPlayer::deleteLater()
{
    _player->setSource(url("video.mkv"));

    _player->play();

    QVERIFY(waitGray(0));

    delete _player;

    _player = NULL;

    int count = _screen->count();

    QTest::qWait(50);

    QCOMPARE(_screen->count(), count);
}

W_TEST(TestFfmpegPlayer)
#include "TestFfmpegPlayer.moc"

#endif // SK_NO_FFMPEGPLAYER
