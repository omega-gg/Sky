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
#include <QPainter>

// Sk includes
#include <WBackendFfmpeg>
#include <WControllerFile>
#include <WControllerMedia>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include <TestVideo.h>

#ifndef SK_NO_BACKENDFFMPEG

// Qt includes
#include <QAudioDevice>
#include <QMediaDevices>

//-------------------------------------------------------------------------------------------------
// TestBackendFfmpeg
//-------------------------------------------------------------------------------------------------

class TestBackendFfmpeg : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void play     ();
    void playAgain();
    void playError();
    void pause    ();
    void resume   ();
    void stop     ();

    void seek  ();
    void repeat();
    void live  ();

    void setSource();
    void clear    ();

    void synchronize();
    void frame      ();
    void rect       ();
    void adjust     ();

    void output      ();
    void outputPaused();
    void quality     ();
    void tracks      ();
    void proxy       ();

    void cast();

    void deleteBackend();

private: // Functions
    QString url(const QString & name) const;

    // NOTE: This plays then stays on the first frame.
    bool load(const QString & name, int time = -1);

    // NOTE: This waits for this frame, with its gray.
    bool wait(WAbstractBackend::FrameState state, int gray = -1);

private: // Variables
    QTemporaryDir _dir;

    TestServer * _server;

    WBackendFfmpeg * _backend;

    WBackendFrame _frame;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestBackendFfmpeg::url(const QString & name) const
{
    return WControllerFile::fileUrl(_dir.path() + '/' + name);
}

bool TestBackendFfmpeg::load(const QString & name, int time)
{
    _backend->loadSource(url(name), -1, time);

    _backend->play ();
    _backend->pause();

    return wait(WAbstractBackend::FrameReset);
}

bool TestBackendFfmpeg::wait(WAbstractBackend::FrameState state, int gray)
{
    for (int i = 0; i < 1000; i++)
    {
        _frame.state = WAbstractBackend::FrameDefault;

        _backend->synchronize(&_frame);

        if (_frame.state == state
            &&
            (gray == -1 || getGray(_frame.textures[0].bits[0]) == gray)) return true;

        QTest::qWait(5);
    }

    return false;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendFfmpeg::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }

    QString path = _dir.path();

    TestVideo video;

    video.audios = 2;

    QVERIFY(createVideo(path + "/tracks.mkv", video));

    video.audios = 0;

    QVERIFY(createVideo(path + "/video.mkv", video));

    video.count = 10;

    QVERIFY(createVideo(path + "/short.mkv", video));
}

void TestBackendFfmpeg::init()
{
    _server = new TestServer;

    _backend = new WBackendFfmpeg;

    _frame = WBackendFrame();
}

void TestBackendFfmpeg::cleanup()
{
    delete _backend;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestBackendFfmpeg::play()
{
    // NOTE: Without a source there is nothing to play.
    _backend->play();

    QCOMPARE(_backend->isStopped(), true);

    _backend->setSource(url("short.mkv"));

    QCOMPARE(_backend->source(), url("short.mkv"));

    _backend->play();

    QCOMPARE(_backend->isPlaying (), true);
    QCOMPARE(_backend->isStarting(), true);

    QTRY_COMPARE(_backend->isLoading(), false);

    QCOMPARE(_backend->hasStarted(), true);

    QCOMPARE(_backend->duration(), 400);

    QCOMPARE(_backend->frameRate(), 25.0);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputMedia);

    QCOMPARE(_backend->isLive(), false);
    QCOMPARE(_backend->isVbml(), false);

    QTRY_COMPARE(_backend->hasEnded(), true);
}

void TestBackendFfmpeg::playAgain()
{
    _backend->setSource(url("short.mkv"));

    _backend->setSpeed(4.0);

    _backend->play();

    QTRY_COMPARE(_backend->hasEnded(), true);

    _backend->replay();

    QTRY_COMPARE(_backend->hasEnded(), false);

    QTRY_COMPARE(_backend->hasEnded(), true);
}

void TestBackendFfmpeg::playError()
{
    QSignalSpy spy(_backend, SIGNAL(error(const QString &)));

    _backend->setSource(url("none.mkv"));

    _backend->play();

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_backend->isStopped(), true);
    QCOMPARE(_backend->isLoading(), false);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputNone);

    // NOTE: We can try again.
    _backend->play();

    QTRY_COMPARE(spy.count(), 2);
}

void TestBackendFfmpeg::pause()
{
    QVERIFY(load("video.mkv"));

    QCOMPARE(_backend->isPaused(), true);

    QTRY_COMPARE(_backend->currentTime(), 0);

    QTest::qWait(100);

    QCOMPARE(_backend->currentTime(), 0);

    _backend->play();

    QCOMPARE(_backend->isPlaying(), true);

    QTRY_VERIFY(_backend->currentTime() > 0);
}

// NOTE: The playback starts from the current time.
void TestBackendFfmpeg::resume()
{
    _backend->loadSource(url("video.mkv"), 2000, 1000);

    QCOMPARE(_backend->duration(), 2000);

    _backend->play();

    QCOMPARE(_backend->isResuming(), true);

    QTRY_COMPARE(_backend->isLoading(), false);

    QVERIFY(_backend->currentTime() >= 1000);
}

void TestBackendFfmpeg::stop()
{
    QVERIFY(load("video.mkv", 1000));

    QTRY_COMPARE(_backend->currentTime(), 1000);

    _backend->stop();

    QCOMPARE(_backend->isStopped (), true);
    QCOMPARE(_backend->hasStarted(), false);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputNone);

    QVERIFY(wait(WAbstractBackend::FrameClear));
}

//-------------------------------------------------------------------------------------------------

void TestBackendFfmpeg::seek()
{
    QVERIFY(load("video.mkv"));

    _backend->seek(1500);

    QCOMPARE(_backend->currentTime(), 1500);

    QCOMPARE(_backend->isBuffering(), true);

    QVERIFY(wait(WAbstractBackend::FrameUpdate, 7));

    QTRY_COMPARE(_backend->isBuffering(), false);

    QCOMPARE(_backend->currentTime(), 1480);
}

void TestBackendFfmpeg::repeat()
{
    _backend->setSource(url("short.mkv"));

    _backend->setRepeat(true);

    _backend->setSpeed(4.0);

    int count = 0;

    connect(_backend, &WAbstractBackend::currentTimeChanged, _server, [this, &count]()
    {
        if (_backend->currentTime() == 0) count++;
    });

    _backend->play();

    QTRY_VERIFY(count > 2);

    QCOMPARE(_backend->hasEnded (), false);
    QCOMPARE(_backend->isPlaying(), true);
}

// NOTE: A live source has no duration.
void TestBackendFfmpeg::live()
{
    TestVideo video;

    video.codec = "mpeg2video";

    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/live.m2v", video));

    _server->replies.insert("/live.mpg",
                            "HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n"
                            + WControllerFile::readFile(_dir.path() + "/live.m2v"));

    _backend->setSource(_server->url("/live.mpg"));

    _backend->play();

    QTRY_COMPARE(_backend->isLive(), true);

    QCOMPARE(_backend->isPlaying(), true);
}

//-------------------------------------------------------------------------------------------------

// NOTE: The playback goes on with the next source.
void TestBackendFfmpeg::setSource()
{
    _backend->setSource(url("video.mkv"));

    _backend->play();

    QTRY_COMPARE(_backend->isLoading(), false);

    QCOMPARE(_backend->duration(), 2000);

    _backend->setSource(url("short.mkv"));

    QCOMPARE(_backend->isLoading(), true);
    QCOMPARE(_backend->isPlaying(), true);

    QCOMPARE(_backend->duration(), -1);

    QTRY_COMPARE(_backend->isLoading(), false);

    QCOMPARE(_backend->duration(), 400);
}

void TestBackendFfmpeg::clear()
{
    QVERIFY(load("video.mkv"));

    _backend->clear();

    QCOMPARE(_backend->source(), QString());

    QCOMPARE(_backend->isStopped(), true);

    QVERIFY(wait(WAbstractBackend::FrameClear));
}

//-------------------------------------------------------------------------------------------------

void TestBackendFfmpeg::synchronize()
{
    QVERIFY(wait(WAbstractBackend::FrameClear));

    QVERIFY(load("video.mkv", 1160));

    QCOMPARE(_frame.textures[0].size, QSize(64, 48));
    QCOMPARE(_frame.textures[1].size, QSize(32, 24));
    QCOMPARE(_frame.textures[2].size, QSize(32, 24));

    QVERIFY(_frame.textures[0].pitch >= 64);
    QVERIFY(_frame.textures[1].pitch >= 32);

    QCOMPARE(getGray(_frame.textures[0].bits[0]), 5);

    // NOTE: The frame is the same.
    QVERIFY(wait(WAbstractBackend::FrameDefault));

    _backend->nextFrame();

    QVERIFY(wait(WAbstractBackend::FrameUpdate, 6));
}

void TestBackendFfmpeg::frame()
{
    QVERIFY(_backend->getFrame    ().isNull());
    QVERIFY(_backend->getFrameGray().isNull());

    QVERIFY(load("video.mkv", 1000));

    _backend->setSize(QSizeF(64, 48));

    _backend->updateFrame();

    QImage image = _backend->getFrameGray();

    QCOMPARE(image.size(), QSize(64, 48));

    QCOMPARE(getGray(image.constBits()[0]), 5);

    // NOTE: The luma goes from 16 to 235.
    int gray = qRound((getLuma(5) - 16) * 255 / 219.0);

    image = _backend->getFrame();

    QCOMPARE(image.size(), QSize(64, 48));

    QVERIFY(qAbs(qRed (image.pixel(10, 10)) - gray) < 5);
    QVERIFY(qAbs(qBlue(image.pixel(10, 10)) - gray) < 5);

    QImage result(64, 48, QImage::Format_RGB32);

    result.fill(Qt::black);

    QPainter painter(&result);

    _backend->drawFrame(&painter, QRect(0, 0, 64, 48));

    painter.end();

    QCOMPARE(result.pixel(10, 10), image.pixel(10, 10));
}

void TestBackendFfmpeg::rect()
{
    _backend->setSize(QSizeF(200, 48));

    QVERIFY(load("video.mkv"));

    QCOMPARE(_backend->getRect(), QRectF(68, 0, 64, 48));

    _backend->setFillMode(WAbstractBackend::Stretch);

    QCOMPARE(_backend->getRect(), QRectF(0, 0, 200, 48));

    _backend->setFillMode(WAbstractBackend::PreserveAspectCrop);

    QCOMPARE(_backend->getRect(), QRectF(0, -51, 200, 150));
}

// NOTE: A paused video shows the adjust.
void TestBackendFfmpeg::adjust()
{
    QVERIFY(load("video.mkv"));

    QVERIFY(wait(WAbstractBackend::FrameDefault));

    QCOMPARE(_frame.adjust.enable, false);

    WBackendAdjust adjust;

    adjust.enable = true;

    adjust.contrast = 1.5f;

    _backend->setAdjust(adjust);

    QVERIFY(wait(WAbstractBackend::FrameUpdate));

    QVERIFY(_frame.adjust == adjust);
}

//-------------------------------------------------------------------------------------------------

// NOTE: The source plays again from the current time.
void TestBackendFfmpeg::output()
{
    QVERIFY(load("tracks.mkv", 1000));

    QTRY_COMPARE(_backend->trackAudio(), 1);

    _backend->setOutput(WAbstractBackend::OutputVideo);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputVideo);

    QTRY_COMPARE(_backend->countAudios(), 0);

    QVERIFY(wait(WAbstractBackend::FrameReset, 5));

    QTRY_COMPARE(_backend->currentTime(), 1000);

    _backend->play();

    _backend->setOutput(WAbstractBackend::OutputAudio);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputAudio);

    QTRY_COMPARE(_backend->countAudios(), 2);

    QCOMPARE(_backend->countVideos(), 0);

    QVERIFY(_backend->currentTime() >= 1000);
}

// NOTE: The audio has its own source, so we load it again.
void TestBackendFfmpeg::outputPaused()
{
    QVERIFY(load("tracks.mkv", 1000));

    QTRY_COMPARE(_backend->currentTime(), 1000);

    _backend->setOutput(WAbstractBackend::OutputAudio);

    QCOMPARE(_backend->isPaused(), true);

    // FIXME: We load again but we wait for the play.
    QEXPECT_FAIL("", "The backend is loading while paused", Continue);
    QCOMPARE(_backend->isLoading(), false);

    if (QMediaDevices::defaultAudioOutput().isNull())
    {
        QSKIP("This computer has no audio device");
    }

    _backend->play();

    QTRY_COMPARE(_backend->isLoading(), false);

    QTRY_COMPARE(_backend->countAudios(), 2);

    QCOMPARE(_backend->countVideos(), 0);

    QVERIFY(_backend->currentTime() >= 1000);

    QEXPECT_FAIL("", "The active output is missing", Continue);
    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputAudio);
}

// NOTE: The variants of an HLS list are for the quality.
void TestBackendFfmpeg::quality()
{
    TestVideo video;

    video.codec = "mpeg2video";

    video.count  = 10;
    video.audios = 0;

    QVERIFY(createVideo(_dir.path() + "/64.ts", video));

    video.width  = 480;
    video.height = 360;

    QVERIFY(createVideo(_dir.path() + "/480.ts", video));

    QByteArray data("#EXTM3U\n");

    foreach (const QByteArray & name, QList<QByteArray>() << "64" << "480")
    {
        QVERIFY(WControllerFile::writeFile(_dir.path() + '/' + name + ".m3u8",
                                           "#EXTM3U\n"
                                           "#EXT-X-TARGETDURATION:1\n"
                                           "#EXTINF:0.4,\n" + name + ".ts\n"
                                           "#EXT-X-ENDLIST\n"));

        data += "#EXT-X-STREAM-INF:BANDWIDTH=" + name + "\n" + name + ".m3u8\n";
    }

    QVERIFY(WControllerFile::writeFile(_dir.path() + "/list.m3u8", data));

    // NOTE: A list takes time to load.
    _backend->setSource(url("list.m3u8"));

    _backend->play();

    QVERIFY(wait(WAbstractBackend::FrameReset));

    QCOMPARE(_frame.textures[0].size, QSize(480, 360));

    _backend->setQuality(WAbstractBackend::Quality144);

    QVERIFY(wait(WAbstractBackend::FrameReset));

    QCOMPARE(_frame.textures[0].size, QSize(64, 48));
}

void TestBackendFfmpeg::tracks()
{
    QVERIFY(load("tracks.mkv"));

    QTRY_COMPARE(_backend->countAudios(), 2);

    QCOMPARE(_backend->countVideos(), 1);

    QCOMPARE(_backend->trackVideo(), 0);
    QCOMPARE(_backend->trackAudio(), 1);

    QCOMPARE(_backend->audioName(2), QString("Second"));

    QSignalSpy spy(_backend, SIGNAL(audiosChanged()));

    _backend->setTrackAudio(2);

    // NOTE: The source plays again with this track.
    QTRY_VERIFY(spy.count());

    QCOMPARE(_backend->trackAudio(), 2);

    QCOMPARE(_backend->isPaused(), true);
}

void TestBackendFfmpeg::proxy()
{
    QByteArray data = WControllerFile::readFile(_dir.path() + "/short.mkv");

    _server->add("/a.mkv", data);

    TestServer server;

    server.add("/a.mkv", data);

    _backend->setProxy("127.0.0.1", server.serverPort());

    _backend->setSource(_server->url("/a.mkv"));

    _backend->play();

    QTRY_COMPARE(_backend->currentTime(), 0);

    QVERIFY(server.requests.first().startsWith("GET http://127.0.0.1"));

    _backend->stop();

    server.requests.clear();

    _backend->clearProxy();

    _backend->play();

    QTRY_COMPARE(_backend->isLoading(), false);

    QCOMPARE(server.requests.count(), 0);
}

//-------------------------------------------------------------------------------------------------

// NOTE: This device refuses the connection. The scan can find other ones.
void TestBackendFfmpeg::cast()
{
#ifdef SK_NO_CHROMECAST
    QSKIP("There is no Chromecast");
#else
    QCOMPARE(_backend->countOutputs(), 1);

    _backend->setScanOutput(true);

    QTcpServer server;

    QVERIFY(server.listen(QHostAddress::LocalHost));

    WChromecastDevice device;

    device.id   = "test";
    device.name = "Test";

    device.address = QHostAddress(QHostAddress::LocalHost);

    device.port = server.serverPort();

    device.video = true;

    server.close();

    QVERIFY(QMetaObject::invokeMethod(_backend, "onDeviceAdded",
                                      Q_ARG(WChromecastDevice, device)));

    int index = _backend->countOutputs() - 1;

    QCOMPARE(_backend->outputAt(index).name, QString("Test"));
    QCOMPARE(_backend->outputAt(index).type, WAbstractBackend::OutputChromecast);

    QVERIFY(load("video.mkv"));

    QSignalSpy spy(_backend, SIGNAL(error(const QString &)));

    _backend->setCurrentOutput(index);

    QCOMPARE(_backend->outputName(), QString("Test"));

    // NOTE: The device has no frame for us.
    QVERIFY(_backend->getFrame    ().isNull());
    QVERIFY(_backend->getFrameGray().isNull());

    _backend->setVolume(0.5);

    _backend->setSpeed(2.0);

    _backend->setSubtitle("subtitle");

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_backend->isStopped(), true);

    // NOTE: The playback comes back here.
    _backend->setCurrentOutput(0);

    QVERIFY(load("video.mkv"));

    int count = _backend->countOutputs();

    QVERIFY(QMetaObject::invokeMethod(_backend, "onDeviceRemoved", Q_ARG(QString, "test")));

    QCOMPARE(_backend->countOutputs(), count - 1);

    _backend->setScanOutput(false);

    QCOMPARE(_backend->countOutputs(), 1);
#endif
}

//-------------------------------------------------------------------------------------------------

void TestBackendFfmpeg::deleteBackend()
{
    _backend->setSource(url("video.mkv"));

    _backend->play();

    QTRY_COMPARE(_backend->isLoading(), false);

    QSignalSpy spy(_backend, SIGNAL(destroyed()));

    QCOMPARE(_backend->deleteBackend(), false);

    QTRY_COMPARE(spy.count(), 1);

    _backend = NULL;
}

W_TEST(TestBackendFfmpeg)
#include "TestBackendFfmpeg.moc"

#endif // SK_NO_BACKENDFFMPEG
