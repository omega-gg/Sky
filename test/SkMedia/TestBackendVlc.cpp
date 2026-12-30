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
#include <WBackendVlc>
#include <WControllerFile>
#include <WControllerMedia>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include <TestWave.h>

#ifndef SK_NO_BACKENDVLC

//-------------------------------------------------------------------------------------------------
// TestBackendVlc
//-------------------------------------------------------------------------------------------------

class TestBackendVlc : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void properties();

    void play     ();
    void playAudio();
    void playError();
    void pause    ();
    void resume   ();
    void stop     ();

    void seek   ();
    void seekEnd();
    void repeat ();

    void deleteBackend();

private: // Functions
    QString url(const QString & name) const;

    // NOTE: A raw video at 25 frames per second, with one gray per 5 frames.
    bool createVideo(const QString & name, int count) const;

    // NOTE: This waits for a new frame with a gray in this range.
    bool wait(int min = 0, int max = 99);

private: // Variables
    QTemporaryDir _dir;

    WBackendVlc * _backend;

    WBackendFrame _frame;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

QString TestBackendVlc::url(const QString & name) const
{
    return WControllerFile::fileUrl(_dir.path() + '/' + name);
}

bool TestBackendVlc::createVideo(const QString & name, int count) const
{
    QByteArray data = "YUV4MPEG2 W64 H48 F25:1 Ip A1:1 C420jpeg\n";

    for (int i = 0; i < count; i++)
    {
        data += "FRAME\n" + QByteArray(64 * 48, 40 + i / 5 * 10) + QByteArray(64 * 24, '\x80');
    }

    return WControllerFile::writeFile(_dir.path() + '/' + name, data);
}

bool TestBackendVlc::wait(int min, int max)
{
    for (int i = 0; i < 1000; i++)
    {
        _frame.state = WAbstractBackend::FrameDefault;

        _backend->synchronize(&_frame);

        if (_frame.state == WAbstractBackend::FrameReset
            ||
            _frame.state == WAbstractBackend::FrameUpdate)
        {
            int gray = (static_cast<uchar> (_frame.textures[0].bits[0]) - 40) / 10;

            if (gray >= min && gray <= max) return true;
        }

        QTest::qWait(5);
    }

    return false;
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendVlc::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }

    QVERIFY(createVideo("video.y4m", 75));

    // NOTE: VLC updates the time every few hundred milliseconds, so we need about a second.
    QVERIFY(createVideo("short.y4m", 30));

    QVERIFY(WControllerFile::writeFile(_dir.path() + "/audio.wav", createWave(500)));
}

void TestBackendVlc::init()
{
    _backend = new WBackendVlc;

    _backend->setVolume(0.0);

    _frame = WBackendFrame();
}

void TestBackendVlc::cleanup()
{
    if (_backend == NULL) return;

    QSignalSpy spy(_backend, SIGNAL(destroyed()));

    _backend->deleteBackend();

    QTRY_COMPARE(spy.count(), 1);
}

//-------------------------------------------------------------------------------------------------

void TestBackendVlc::properties()
{
    QSignalSpy spyOptions(_backend, SIGNAL(optionsChanged     ()));
    QSignalSpy spyCache  (_backend, SIGNAL(networkCacheChanged()));

    QCOMPARE(_backend->networkCache(), -1);

    for (int i = 0; i < 2; i++)
    {
        _backend->setOptions(QStringList("no-audio"));

        _backend->setNetworkCache(100);
    }

    QCOMPARE(_backend->options(), QStringList("no-audio"));

    QCOMPARE(_backend->networkCache(), 100);

    QCOMPARE(spyOptions.count(), 1);
    QCOMPARE(spyCache  .count(), 1);

    // FIXME: A backend that we delete right after its creation is never deleted, so we play first.
    _backend->setSource(url("short.y4m"));

    _backend->play();

    QTRY_COMPARE(_backend->isLoading(), false);
}

//-------------------------------------------------------------------------------------------------

void TestBackendVlc::play()
{
    _backend->setSource(url("short.y4m"));

    _backend->play();

    QCOMPARE(_backend->isPlaying (), true);
    QCOMPARE(_backend->isStarting(), true);

    QTRY_COMPARE(_backend->isLoading(), false);

    QCOMPARE(_backend->hasStarted(), true);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputMedia);

    QCOMPARE(_backend->duration(), 1200);

    QCOMPARE(_backend->frameRate(), 25.0);

    QTRY_COMPARE(_backend->hasEnded(), true);

    _backend->replay();

    QTRY_COMPARE(_backend->hasEnded(), false);

    QTRY_COMPARE(_backend->hasEnded(), true);
}

void TestBackendVlc::playAudio()
{
    _backend->setSource(url("audio.wav"));

    _backend->play();

    QTRY_COMPARE(_backend->hasEnded(), true);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputAudio);
}

void TestBackendVlc::playError()
{
    QSignalSpy spy(_backend, SIGNAL(error(const QString &)));

    _backend->setSource(url("none.y4m"));

    _backend->play();

    QTRY_COMPARE(spy.count(), 1);

    QCOMPARE(_backend->isStopped(), true);
    QCOMPARE(_backend->isLoading(), false);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputNone);
}

void TestBackendVlc::pause()
{
    _backend->setSource(url("video.y4m"));

    _backend->play();

    QTRY_VERIFY(_backend->currentTime() > 0);

    _backend->pause();

    QCOMPARE(_backend->isPaused(), true);

    // NOTE: The last events are still coming.
    QTest::qWait(100);

    int time = _backend->currentTime();

    QTest::qWait(300);

    QCOMPARE(_backend->currentTime(), time);

    _backend->play();

    QCOMPARE(_backend->isPlaying(), true);

    QTRY_VERIFY(_backend->currentTime() > time);
}

// NOTE: The playback starts from the current time.
void TestBackendVlc::resume()
{
    _backend->loadSource(url("video.y4m"), 3000, 2000);

    _backend->play();

    QCOMPARE(_backend->isResuming(), true);

    QVERIFY(wait(10));

    QTRY_COMPARE(_backend->isLoading(), false);

    QVERIFY(_backend->currentTime() >= 2000);
}

void TestBackendVlc::stop()
{
    _backend->setSource(url("video.y4m"));

    _backend->play();

    QVERIFY(wait());

    _backend->stop();

    QCOMPARE(_backend->isStopped (), true);
    QCOMPARE(_backend->hasStarted(), false);

    QCOMPARE(_backend->outputActive(), WAbstractBackend::OutputNone);

    _backend->synchronize(&_frame);

    QCOMPARE(_frame.state, WAbstractBackend::FrameClear);
}

//-------------------------------------------------------------------------------------------------

void TestBackendVlc::seek()
{
    _backend->setSource(url("video.y4m"));

    _backend->play();

    QVERIFY(wait());

    _backend->seek(2000);

    QCOMPARE(_backend->currentTime(), 2000);

    QVERIFY(wait(10));

    _backend->seek(400);

    QVERIFY(wait(2, 4));

    QTRY_COMPARE(_backend->isLoading(), false);
}

// NOTE: Seeking back from near the end is not the end.
void TestBackendVlc::seekEnd()
{
    _backend->setSource(url("video.y4m"));

    _backend->play();

    QVERIFY(wait());

    for (int i = 0; i < 5; i++)
    {
        _backend->seek(2800);

        QTest::qWait(60);

        _backend->seek(400);

        QVERIFY(wait(2, 4));
    }

    QCOMPARE(_backend->hasEnded (), false);
    QCOMPARE(_backend->isPlaying(), true);
}

void TestBackendVlc::repeat()
{
    _backend->setSource(url("short.y4m"));

    _backend->setRepeat(true);

    _backend->play();

    // NOTE: The last frames, then the first ones.
    QVERIFY(wait(4));
    QVERIFY(wait(0, 2));

    QCOMPARE(_backend->hasEnded (), false);
    QCOMPARE(_backend->isPlaying(), true);
}

//-------------------------------------------------------------------------------------------------

void TestBackendVlc::deleteBackend()
{
    _backend->setSource(url("video.y4m"));

    _backend->play();

    QVERIFY(wait());

    QSignalSpy spy(_backend, SIGNAL(destroyed()));

    QCOMPARE(_backend->deleteBackend(), false);

    QTRY_COMPARE(spy.count(), 1);

    _backend = NULL;
}

W_TEST(TestBackendVlc)
#include "TestBackendVlc.moc"

#endif // SK_NO_BACKENDVLC
