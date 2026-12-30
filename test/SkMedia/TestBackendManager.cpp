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
#include <WBackendManager>
#include <WControllerApplication>
#include <WControllerMedia>
#include <WControllerPlaylist>
#include <WPlayer>

// Test includes
#include <Test.h>
#include <TestBackend.h>
#include <TestPlayerBackend.h>
#include <TestServer.h>

//-------------------------------------------------------------------------------------------------
// TestManager
//-------------------------------------------------------------------------------------------------

class TestManagerPrivate : public WBackendManagerPrivate
{
public:
    TestManagerPrivate(WBackendManager * p) : WBackendManagerPrivate(p) {}

public: // Interface
    void setPlayer(TestPlayerBackend * player)
    {
        items.first().backend->deleteBackend();

        items.first().backend = player;

        backend          = player;
        backendInterface = player;
    }
};

// NOTE: This manager has our own player, so there is no playback.
class TestManager : public WBackendManager
{
public:
    TestManager(TestPlayerBackend * player) : WBackendManager(new TestManagerPrivate(this))
    {
        static_cast<TestManagerPrivate *> (sk_d)->setPlayer(player);

        connect(player, SIGNAL(outputAdded(const WBackendOutput &)),
                this,   SLOT(onOutputAdded(const WBackendOutput &)));

        connect(player, SIGNAL(outputRemoved(int)), this, SLOT(onOutputRemoved(int)));
    }
};

//-------------------------------------------------------------------------------------------------
// TestBackendManager
//-------------------------------------------------------------------------------------------------

class TestBackendManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void play     ();
    void pause    ();
    void stop     ();
    void seek     ();
    void seekStart();
    void setSource();
    void clear    ();

    void load     ();
    void loadSeek ();
    void loadStop ();
    void loadError();
    void loadEmpty();

    void properties();
    void outputs   ();
    void frames    ();

    void update();
    void tracks();
    void error ();

    void multi      ();
    void multiSeek  ();
    void multiNext  ();
    void multiEnd   ();
    void multiShort ();
    void multiPause ();
    void multiState ();
    void multiSource();

    void hub    ();
    void channel();

    void interactive    ();
    void interactiveEnd ();
    void interactiveArg ();

private: // Functions
    bool loadVbml(const QByteArray & vbml, int time = -1);

    // NOTE: This waits for these calls of the player.
    bool wait(const QString & calls);

    QString text() const;

private: // Variables
    TestServer * _server;
    TestLoader * _loader;

    WBackendManager   * _manager;
    TestPlayerBackend * _player;
};

//-------------------------------------------------------------------------------------------------
// Static variables

static const char * VBML_LIST = "source:\n"
                                "    track:\n"
                                "        duration: 0:10\n"
                                "        source: ftp://a.gg/a.mp4\n"
                                "    track:\n"
                                "        duration: 0:20\n"
                                "        source: ftp://a.gg/b.mp4\n"
                                "        at: 0:05\n";

static const char * VBML_INTERACTIVE = "type: interactive\n"
                                       "context: a,b\n"
                                       "source:\n"
                                       "    track:\n"
                                       "        id: a\n"
                                       "        duration: 0:10\n"
                                       "        source: ftp://a.gg/a.mp4\n"
                                       "    track:\n"
                                       "        id: b\n"
                                       "        duration: 0:20\n"
                                       "        source: ftp://a.gg/b.mp4\n"
                                       "    track:\n"
                                       "        id: c\n"
                                       "        duration: 0:10\n"
                                       "        source: ftp://a.gg/c.mp4\n"
                                       "KEY: |\n"
                                       "    RETURN \"c\"\n";

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: This plays the VBML until the player gets its source.
bool TestBackendManager::loadVbml(const QByteArray & vbml, int time)
{
    _server->add("/a.vbml", WControllerPlaylist::vbml().toUtf8() + vbml);

    QSignalSpy spy(_manager, SIGNAL(loaded()));

    _manager->loadSource(_server->url("/a.vbml"), -1, time);

    _manager->play();

    return spy.wait();
}

bool TestBackendManager::wait(const QString & calls)
{
    for (int i = 0; i < 1000 && _player->calls.join(' ') != calls; i++)
    {
        QTest::qWait(5);
    }

    return (_player->text() == calls);
}

// NOTE: The times and the position of the manager.
QString TestBackendManager::text() const
{
    return QString("%1 %2 %3 %4 %5").arg(_manager->currentTime()).arg(_manager->duration())
                                    .arg(_manager->getTimeA()).arg(_manager->getTimeB())
                                    .arg(_manager->getStart());
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestBackendManager::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }
}

void TestBackendManager::init()
{
    wControllerMedia->clearMedias();

    _server = new TestServer;
    _loader = new TestLoader(_server->url(""));

    _player = new TestPlayerBackend;

    _manager = new TestManager(_player);
}

void TestBackendManager::cleanup()
{
    delete _manager;

    delete _loader;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

// NOTE: This one has the real player.
void TestBackendManager::create()
{
    WBackendManager manager;

    QCOMPARE(manager.getUrlSource(), QString());

    QCOMPARE(manager.getTimeA(), -1);
    QCOMPARE(manager.getTimeB(), -1);
    QCOMPARE(manager.getStart(),  0);

    manager.setProxy("127.0.0.1", 1);

    manager.clearProxy();
}

//-------------------------------------------------------------------------------------------------

void TestBackendManager::play()
{
    QSignalSpy spy(_manager, SIGNAL(loaded()));

    _manager->play();

    QVERIFY(_manager->isStopped());

    _manager->loadSource("ftp://a.gg/a.mp4", 10000, 3000);

    QCOMPARE(_player->text(), QString());

    for (int i = 0; i < 2; i++)
    {
        _manager->play();
    }

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play"));

    QCOMPARE(_player->duration   (), 10000);
    QCOMPARE(_player->currentTime(),  3000);

    QVERIFY(_manager->isPlaying());

    QCOMPARE(spy.count(), 1);
}

void TestBackendManager::pause()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play ();
    _manager->pause();

    QVERIFY(_manager->isPaused());

    _manager->play();

    QVERIFY(_manager->isPlaying());

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play pause play"));
}

void TestBackendManager::stop()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play();

    _player->setProgress(0.5);

    _player->setOutputActive(WAbstractBackend::OutputMedia);

    _manager->stop();

    QVERIFY(_manager->isStopped());

    QCOMPARE(_manager->progress(), 0.0);

    QCOMPARE(_manager->outputActive(), WAbstractBackend::OutputNone);

    // NOTE: The player is no longer connected.
    _player->setProgress(0.7);

    QCOMPARE(_manager->progress(), 0.0);

    _manager->play();

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play stop play"));

    QCOMPARE(_manager->progress(), 0.7);
}

void TestBackendManager::seek()
{
    _manager->loadSource("ftp://a.gg/a.mp4", 10000);

    _manager->play();

    _player->calls.clear();

    _manager->seek( 5000);
    _manager->seek(20000);

    QCOMPARE(_player->text(), QString("seek:5000 seek:10000"));

    QCOMPARE(_manager->currentTime(), 10000);
}

// NOTE: We are not playing yet.
void TestBackendManager::seekStart()
{
    _manager->loadSource("ftp://a.gg/a.mp4", 10000);

    _manager->seek(5000);

    _manager->play();

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play"));

    QCOMPARE(_player->currentTime(), 5000);
}

void TestBackendManager::setSource()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play();

    _manager->loadSource("ftp://a.gg/b.mp4");

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play pause "
                                      "stop source:ftp://a.gg/b.mp4 play"));

    QVERIFY(_manager->isPlaying());
}

void TestBackendManager::clear()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play();

    _manager->clear();

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play stop"));

    QVERIFY(_manager->isStopped());

    QCOMPARE(_manager->source(), QString());
}

//-------------------------------------------------------------------------------------------------

void TestBackendManager::load()
{
    QSignalSpy spy(_manager, SIGNAL(loaded()));

    _manager->loadSource("http://test.gg/source/a");

    _manager->play();

    QVERIFY(_manager->isPlaying ());
    QVERIFY(_manager->isStarting());

    QCOMPARE(_player->text(), QString());

    _server->add("/source/a", "media: ftp://a.gg/a.mp4");

    QVERIFY(spy.wait());

    QCOMPARE(_player->text(), QString("source:http://test.gg/source/a play"));

    QCOMPARE(_manager->getUrlSource(), QString("http://test.gg/source/a"));
}

void TestBackendManager::loadSeek()
{
    QSignalSpy spy(_manager, SIGNAL(loaded()));

    _manager->loadSource("http://test.gg/source/a", 10000, 2000);

    _manager->play();

    QVERIFY(_manager->isResuming());

    _manager->seek(5000);

    _server->add("/source/a", "media: ftp://a.gg/a.mp4");

    QVERIFY(spy.wait());

    QCOMPARE(_player->currentTime(), 5000);

    QVERIFY(_player->isPlaying());

    QCOMPARE(spy.count(), 1);
}

void TestBackendManager::loadStop()
{
    QSignalSpy spy(_manager, SIGNAL(loaded()));

    _manager->loadSource("http://test.gg/source/a");

    _manager->play();
    _manager->stop();

    _server->add("/source/a", "media: ftp://a.gg/a.mp4");

    QVERIFY(spy.wait());

    QVERIFY(_manager->isStopped());
    QVERIFY(_player ->isStopped());

    _manager->play();

    QVERIFY(_player->isPlaying());
}

void TestBackendManager::loadError()
{
    _server->add("/source/a", "", "Content-Type: text/plain", "404 Not Found");

    _manager->loadSource("http://test.gg/source/a");

    _manager->play();

    QTRY_VERIFY(_manager->isStopped());

    QCOMPARE(_player->text(), QString());
}

void TestBackendManager::loadEmpty()
{
    _server->add("/source/a", "media: ");

    _manager->loadSource("http://test.gg/source/a");

    _manager->play();

    QTRY_VERIFY(_manager->isStopped());

    QCOMPARE(_player->text(), QString());
}

//-------------------------------------------------------------------------------------------------

void TestBackendManager::properties()
{
    _player->calls.clear();

    _manager->setVolume(0.5);
    _manager->setSpeed (2.0);

    _manager->setOutput    (WAbstractBackend::OutputAudio);
    _manager->setQuality   (WAbstractBackend::Quality720);
    _manager->setSourceMode(WAbstractBackend::SourceAudio);

    _manager->setFillMode(WAbstractBackend::Stretch);

    _manager->setSize(QSizeF(10, 20));

    _manager->setScanOutput(true);

    WBackendAdjust adjust;

    adjust.enable = true;

    _manager->setAdjust(adjust);

    QCOMPARE(_player->text(), QString("volume:0.5 speed:2 output:%1 quality:%2 mode:%3 "
                                      "fillMode:%4 size:10 scan:1 adjust:1")
                              .arg(WAbstractBackend::OutputAudio)
                              .arg(WAbstractBackend::Quality720)
                              .arg(WAbstractBackend::SourceAudio)
                              .arg(WAbstractBackend::Stretch));

    _manager->setRepeat(true);

    QVERIFY(_player->repeat());

    _manager->setSubtitle("a.srt");

    QCOMPARE(_player->subtitle(), QString("a.srt"));

    WPlayer player;

    _manager->setPlayer(&player);

    QCOMPARE(_player->player(), &player);

    _manager->setPlayer(NULL);
}

void TestBackendManager::outputs()
{
    int count = _manager->countOutputs();

    const WBackendOutput * outputA = _player->addOutput(WBackendOutput("a"));
    const WBackendOutput * outputB = _player->addOutput(WBackendOutput("b"));

    QCOMPARE(_manager->countOutputs(), count + 2);

    QCOMPARE(_manager->outputAt(count).name, QString("a"));

    _player->calls.clear();

    _manager->setCurrentOutput(count + 1);

    QCOMPARE(_player->text(), QString("current:b"));

    _player->removeOutput(outputA);

    QCOMPARE(_manager->countOutputs(), count + 1);

    QCOMPARE(_manager->outputAt(count).name, QString("b"));

    _player->removeOutput(outputB);

    QCOMPARE(_manager->countOutputs(), count);

    QCOMPARE(_manager->currentOutput(), -1);
}

void TestBackendManager::frames()
{
    _player->image = QImage(4, 2, QImage::Format_RGB32);

    QCOMPARE(_manager->getFrame    ().size(), QSize(4, 2));
    QCOMPARE(_manager->getFrameGray().size(), QSize(4, 2));

    QCOMPARE(_manager->getRect(), QRectF(0, 0, 4, 2));

    QVERIFY(_manager->createNode() == NULL);

    _player->calls.clear();

    _manager->drawFrame(NULL, QRect());

    _manager->updateFrame();

    _manager->synchronize(NULL);

    QCOMPARE(_player->text(), QString("draw update synchronize"));
}

//-------------------------------------------------------------------------------------------------

void TestBackendManager::update()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play();

    _player->setStateLoad(WAbstractBackend::StateLoadBuffering);

    QVERIFY(_manager->isBuffering());

    _player->setStateLoad(WAbstractBackend::StateLoadDefault);

    QVERIFY(_manager->isLoading() == false);

    _player->setLive(true);

    QVERIFY(_manager->isLive());

    _player->setDuration   (10000);
    _player->setCurrentTime(1000);

    QCOMPARE(text(), QString("1000 10000 -1 -1 0"));

    _player->setProgress (0.5);
    _player->setFrameRate(25.0);

    QCOMPARE(_manager->progress (), 0.5);
    QCOMPARE(_manager->frameRate(), 25.0);

    _player->setOutputActive (WAbstractBackend::OutputAudio);
    _player->setQualityActive(WAbstractBackend::Quality720);

    QCOMPARE(_manager->outputActive (), WAbstractBackend::OutputAudio);
    QCOMPARE(_manager->qualityActive(), WAbstractBackend::Quality720);

    QSignalSpy spy(_manager, SIGNAL(ended()));

    _player->setEnded(true);

    QVERIFY(_manager->hasEnded());

    QCOMPARE(spy.count(), 1);

    _player->setState(WAbstractBackend::StateStopped);

    QVERIFY(_manager->isStopped ());
    QVERIFY(_manager->hasStarted() == false);
}

void TestBackendManager::tracks()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play();

    QList<WBackendTrack> list;

    list << WBackendTrack(0, WAbstractBackend::TrackVideo, "a")
         << WBackendTrack(1, WAbstractBackend::TrackAudio, "b")
         << WBackendTrack(2, WAbstractBackend::TrackAudio, "c");

    _player->applyTracks(list, 0, 1);

    QCOMPARE(_manager->videos().count(), 1);
    QCOMPARE(_manager->audios().count(), 2);

    QCOMPARE(_manager->trackVideo(), 0);
    QCOMPARE(_manager->trackAudio(), 1);

    _player->calls.clear();

    _manager->setTrackAudio(2);

    QCOMPARE(_player->text(), QString("audio:2"));

    QCOMPARE(_player->trackAudio(), 2);
}

void TestBackendManager::error()
{
    _manager->loadSource("ftp://a.gg/a.mp4");

    _manager->play();

    QSignalSpy spy(_manager, SIGNAL(error(const QString &)));

    _player->stopError("a");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(spy.first().first().toString(), QString("a"));

    QVERIFY(_manager->isStopped());
}

//-------------------------------------------------------------------------------------------------

void TestBackendManager::multi()
{
    QVERIFY(loadVbml(VBML_LIST));

    QCOMPARE(_player->text(), QString("source:ftp://a.gg/a.mp4 play"));

    QVERIFY(_manager->isVbml());

    QCOMPARE(text(), QString("-1 30000 0 10000 0"));

    _player->setDuration   (60000);
    _player->setCurrentTime(1000);

    QCOMPARE(text(), QString("1000 30000 0 10000 0"));

    // NOTE: The properties of a media are not ours.
    _player->setState(WAbstractBackend::StatePaused);

    QVERIFY(_manager->isPlaying());

    _manager->stop();

    QCOMPARE(_player->text(), QString("stop"));

    QVERIFY(_manager->isStopped());
}

void TestBackendManager::multiSeek()
{
    QVERIFY(loadVbml(VBML_LIST));

    _player->calls.clear();

    _player->setDuration(60000);

    _manager->seek(5000);

    QCOMPARE(_player->text(), QString("seek:5000"));

    _manager->seek(15000);

    QVERIFY(wait("pause stop source:ftp://a.gg/b.mp4 play"));

    QCOMPARE(text(), QString("15000 30000 10000 30000 5000"));

    QCOMPARE(_player->currentTime(), 10000);

    _player->setDuration(60000);

    _manager->seek(20000);

    QCOMPARE(_player->text(), QString("seek:15000"));

    _manager->seek(1000);

    QVERIFY(wait("pause stop source:ftp://a.gg/a.mp4 play"));

    QCOMPARE(_player->currentTime(), 1000);
}

void TestBackendManager::multiNext()
{
    QVERIFY(loadVbml(VBML_LIST));

    _player->calls.clear();

    _player->setDuration(60000);

    _player->setCurrentTime(10000);

    QVERIFY(wait("pause stop source:ftp://a.gg/b.mp4 play"));

    QCOMPARE(text(), QString("10000 30000 10000 30000 5000"));

    QCOMPARE(_player->currentTime(), 5000);

    _player->setDuration(60000);

    _player->setCurrentTime(6000);

    QCOMPARE(_manager->currentTime(), 11000);
}

void TestBackendManager::multiEnd()
{
    QVERIFY(loadVbml(VBML_LIST, 15000));

    _player->calls.clear();

    _player->setDuration(60000);

    QSignalSpy spy(_manager, SIGNAL(ended()));

    _player->setCurrentTime(24999);

    QCOMPARE(_manager->currentTime(), 29999);

    _player->setCurrentTime(25000);

    QCOMPARE(_player->text(), QString("stop"));

    QCOMPARE(spy.count(), 1);

    QVERIFY(_manager->hasEnded());
}

// NOTE: The media is shorter than its source, so we use our own clock until the next one.
void TestBackendManager::multiShort()
{
    QVERIFY(loadVbml(VBML_LIST));

    _player->calls.clear();

    _player->setDuration(9800);

    _player->setCurrentTime(9700);

    _player->setEnded(true);

    QCOMPARE(_player->text(), QString("stop"));

    QVERIFY(wait("source:ftp://a.gg/b.mp4 play"));

    QCOMPARE(_manager->getTimeA(), 10000);

    QVERIFY(_manager->isPlaying());
}

void TestBackendManager::multiPause()
{
    QVERIFY(loadVbml(VBML_LIST));

    _player->calls.clear();

    _player->setDuration(60000);

    _player->setStateLoad(WAbstractBackend::StateLoadBuffering);
    _player->setStateLoad(WAbstractBackend::StateLoadDefault);

    _player->setCurrentTime(9800);

    _manager->pause();

    QVERIFY(_manager->isPaused());

    // NOTE: The time stays the same and we don't go to the next source.
    QTest::qWait(400);

    QCOMPARE(_player->text(), QString("pause"));

    QCOMPARE(_manager->currentTime(), 9800);

    _manager->play();

    QVERIFY(wait("play pause stop source:ftp://a.gg/b.mp4 play"));
}

void TestBackendManager::multiState()
{
    QVERIFY(loadVbml(VBML_LIST));

    _player->setStateLoad(WAbstractBackend::StateLoadBuffering);

    QVERIFY(_manager->isBuffering());

    _player->setDuration   (60000);
    _player->setCurrentTime(1000);

    _player->setStateLoad(WAbstractBackend::StateLoadDefault);

    QVERIFY(_manager->isLoading() == false);

    // NOTE: Between two updates we use our own clock.
    QTRY_VERIFY(_manager->currentTime() > 1000);
}

// NOTE: Another source while we play a list.
void TestBackendManager::multiSource()
{
    QVERIFY(loadVbml(VBML_LIST, 5000));

    _player->calls.clear();

    _manager->loadSource("ftp://a.gg/c.mp4", 1000);

    QCOMPARE(_player->text(), QString("pause stop source:ftp://a.gg/c.mp4 play"));

    QCOMPARE(text(), QString("-1 1000 -1 -1 0"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: A hub plays the same media again until its end.
void TestBackendManager::hub()
{
    QVERIFY(loadVbml("source:\n"
                     "    hub:\n"
                     "        duration: 1:00:00\n"
                     "        source: ftp://a.gg/a.mp4\n", 5000));

    _player->calls.clear();

    _player->setDuration(10000);

    _player->setCurrentTime(6000);

    QCOMPARE(text(), QString("6000 3600000 0 3600000 0"));

    _manager->seek(38000);

    QCOMPARE(_player->text(), QString("seek:8000"));

    // NOTE: We stay in the same loop.
    _player->setCurrentTime(9000);

    QCOMPARE(_manager->currentTime(), 39000);
}

void TestBackendManager::channel()
{
    QByteArray data = "type: channel\n"
                      "timezone: Europe/Paris\n"
                      "source:\n";

    for (int i = 0; i < 7; i++)
    {
        data.append("    track:\n"
                    "        duration: 24:00:00\n"
                    "        source: ftp://a.gg/" + QByteArray::number(i) + ".mp4\n");
    }

    QVERIFY(loadVbml(data));

    QDateTime date = WControllerApplication::currentDateUtc("Europe/Paris");

    int time = WControllerApplication::getMsecsWeek(date);

    QVERIFY(qAbs(_manager->currentTime() - time) < 1000);

    QVERIFY(_manager->isLive());

    QCOMPARE(_manager->duration(), 7 * 24 * 3600000);

    QCOMPARE(_player->currentTime(), _manager->currentTime() - _manager->getTimeA());
}

//-------------------------------------------------------------------------------------------------

void TestBackendManager::interactive()
{
    QVERIFY(loadVbml(VBML_INTERACTIVE));

    QCOMPARE(text(), QString("0 30000 0 10000 0"));

    QCOMPARE(_manager->contextId(), QString("a"));

    QVERIFY(_manager->source().endsWith("#ctx=" + _manager->context() + "&id=a"));

    _player->calls.clear();

    _player->setDuration(60000);

    _manager->seek(15000);

    QVERIFY(wait("pause stop source:ftp://a.gg/b.mp4 play"));

    QCOMPARE(text(), QString("15000 30000 10000 30000 0"));

    QCOMPARE(_player->currentTime(), 5000);

    QCOMPARE(_manager->contextId(), QString("b"));

    QVERIFY(_manager->source().endsWith("&t=15&id=b"));
}

void TestBackendManager::interactiveEnd()
{
    QVERIFY(loadVbml(VBML_INTERACTIVE, 15000));

    _player->calls.clear();

    _player->setDuration(60000);

    _player->setCurrentTime(20000);

    QCOMPARE(_player->text(), QString("pause"));

    QVERIFY(_manager->hasEnded());

    QCOMPARE(_manager->currentTime(), -1);

    // NOTE: The next time we go back to the start.
    QVERIFY(_manager->source().endsWith("#ctx=" + _manager->context()));
}

// NOTE: The script of the VBML changes what comes after the current source.
void TestBackendManager::interactiveArg()
{
    QVERIFY(loadVbml(VBML_INTERACTIVE, 1000));

    _player->calls.clear();

    _manager->loadSource(_manager->source() + "&arg=key,1", 30000, 1000);

    QVERIFY(_manager->isBuffering());

    QVERIFY(wait("pause stop source:ftp://a.gg/c.mp4 play"));

    QCOMPARE(text(), QString("10000 20000 10000 20000 0"));

    QCOMPARE(_manager->contextId(), QString("c"));

    QVERIFY(_manager->source().contains("arg=") == false);
}

W_TEST(TestBackendManager)

#include "TestBackendManager.moc"
