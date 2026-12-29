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
#include <WAbstractHook>
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include "TestPlayerBackend.h"

//-------------------------------------------------------------------------------------------------
// HookDefault
//-------------------------------------------------------------------------------------------------

class HookDefault : public WAbstractHook
{
public:
    HookDefault(WAbstractBackend * backend) : WAbstractHook(backend) {}

public: // Protected functions
    using WAbstractHook::applySource;
    using WAbstractHook::applyState;
    using WAbstractHook::applyStateLoad;
    using WAbstractHook::applyCurrentTime;

    using WAbstractHook::applyTracks;
    using WAbstractHook::applyVideos;
    using WAbstractHook::applyAudios;

    using WAbstractHook::addOutput;
    using WAbstractHook::removeOutput;

    using WAbstractHook::setState;
    using WAbstractHook::setStateLoad;
    using WAbstractHook::setVbml;
    using WAbstractHook::setLive;
    using WAbstractHook::setStarted;
    using WAbstractHook::setEnded;
    using WAbstractHook::setCurrentTime;
    using WAbstractHook::setDuration;
    using WAbstractHook::setProgress;
    using WAbstractHook::setOutputActive;
    using WAbstractHook::setQualityActive;
    using WAbstractHook::setContext;
    using WAbstractHook::setChapters;
    using WAbstractHook::setAmbient;
    using WAbstractHook::setSubtitles;

    using WAbstractHook::backendSetSource;
    using WAbstractHook::backendPlay;
    using WAbstractHook::backendPause;
    using WAbstractHook::backendStop;
    using WAbstractHook::backendSetVolume;
    using WAbstractHook::backendDelete;
    using WAbstractHook::backendSeek;
    using WAbstractHook::backendSetSpeed;
    using WAbstractHook::backendSetOutput;
    using WAbstractHook::backendSetQuality;
    using WAbstractHook::backendSetSourceMode;
    using WAbstractHook::backendSetFillMode;
    using WAbstractHook::backendSetVideo;
    using WAbstractHook::backendSetAudio;
    using WAbstractHook::backendSetScanOutput;
    using WAbstractHook::backendSetCurrentOutput;
    using WAbstractHook::backendSetAdjust;
    using WAbstractHook::backendSetSize;
    using WAbstractHook::backendSynchronize;
    using WAbstractHook::backendDrawFrame;
    using WAbstractHook::backendUpdateFrame;
    using WAbstractHook::backendGetFrame;
    using WAbstractHook::backendGetFrameGray;
    using WAbstractHook::backendRect;

protected: // WAbstractHook implementation
    /* virtual */ bool hookCheck(const QString & url) { return url.startsWith("hook"); }
};

//-------------------------------------------------------------------------------------------------
// TestAbstractHook
//-------------------------------------------------------------------------------------------------

class TestAbstractHook : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void playback();
    void apply   ();
    void replies ();
    void backend ();

    void filterActive ();
    void filterDeleted();

private: // Variables
    TestPlayerBackend * _backend;

    HookDefault * _hook;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestAbstractHook::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestAbstractHook::init()
{
    _backend = new TestPlayerBackend;

    _hook = new HookDefault(_backend);
}

void TestAbstractHook::cleanup()
{
    // NOTE: This deletes the hook too.
    delete _backend;
}

//-------------------------------------------------------------------------------------------------

void TestAbstractHook::playback()
{
    QCOMPARE(_hook->backend(), _backend);

    QVERIFY(_hook->check("hook:a"));

    QVERIFY(_hook->check("a") == false);

    // NOTE: By default everything goes to the backend.
    _hook->loadSource("a.mp4", 1000, 100);

    QCOMPARE(_backend->duration   (), 1000);
    QCOMPARE(_backend->currentTime(), 100);

    _hook->play  ();
    _hook->seek  (10);
    _hook->pause ();
    _hook->replay();
    _hook->stop  ();
    _hook->clear ();

    QCOMPARE(_backend->text(),
             QString("source:a.mp4 play seek:10 pause play stop source:"));

    // NOTE: The hook has its own source.
    _hook->applySource("a.mp3");

    QVERIFY(_hook->source().isEmpty());

    QVERIFY(_hook->sourceIsVideo());

    QVERIFY(_hook->sourceIsAudio() == false);
}

void TestAbstractHook::apply()
{
    QSignalSpy spySource(_backend, SIGNAL(sourceChanged     ()));
    QSignalSpy spyState (_backend, SIGNAL(stateChanged      ()));
    QSignalSpy spyLoad  (_backend, SIGNAL(stateLoadChanged  ()));
    QSignalSpy spyTime  (_backend, SIGNAL(currentTimeChanged()));

    // NOTE: These don't send the signals.
    _hook->applySource     ("a");
    _hook->applyState      (WAbstractBackend::StatePlaying);
    _hook->applyStateLoad  (WAbstractBackend::StateLoadBuffering);
    _hook->applyCurrentTime(10);

    QCOMPARE(_backend->source     (), QString("a"));
    QCOMPARE(_backend->state      (), WAbstractBackend::StatePlaying);
    QCOMPARE(_backend->stateLoad  (), WAbstractBackend::StateLoadBuffering);
    QCOMPARE(_backend->currentTime(), 10);

    QCOMPARE(spySource.count(), 0);
    QCOMPARE(spyState .count(), 0);
    QCOMPARE(spyLoad  .count(), 0);
    QCOMPARE(spyTime  .count(), 0);
}

void TestAbstractHook::replies()
{
    QList<WBackendTrack> tracks;

    tracks.append(WBackendTrack(1, WAbstractBackend::TrackVideo, "a"));
    tracks.append(WBackendTrack(2, WAbstractBackend::TrackAudio, "b"));

    _hook->applyTracks(tracks, 1, 2);

    QCOMPARE(_backend->trackVideo(), 1);
    QCOMPARE(_backend->trackAudio(), 2);

    _hook->applyVideos(QList<WBackendTrack>());
    _hook->applyAudios(QList<WBackendTrack>());

    QCOMPARE(_backend->countVideos(), 0);
    QCOMPARE(_backend->countAudios(), 0);

    const WBackendOutput * output = _hook->addOutput(WBackendOutput("a"));

    QCOMPARE(_backend->indexOutput(output), 1);

    QVERIFY(_hook->removeOutput(output));

    QCOMPARE(_backend->countOutputs(), 1);

    _hook->setState        (WAbstractBackend::StatePlaying);
    _hook->setStateLoad    (WAbstractBackend::StateLoadBuffering);
    _hook->setVbml         (true);
    _hook->setLive         (true);
    _hook->setStarted      (false);
    _hook->setCurrentTime  (10);
    _hook->setDuration     (100);
    _hook->setProgress     (0.5);
    _hook->setOutputActive (WAbstractBackend::OutputAudio);
    _hook->setQualityActive(WAbstractBackend::Quality720);
    _hook->setContext      ("a", "b");
    _hook->setChapters     (QList<WChapter>() << WChapter(1));
    _hook->setAmbient      ("a");
    _hook->setSubtitles    (QList<WSubtitle>() << WSubtitle("a"));

    QVERIFY(_backend->isPlaying  ());
    QVERIFY(_backend->isBuffering());
    QVERIFY(_backend->isVbml     ());
    QVERIFY(_backend->isLive     ());

    QVERIFY(_backend->hasStarted() == false);

    QCOMPARE(_backend->currentTime      (), 10);
    QCOMPARE(_backend->duration         (), 100);
    QCOMPARE(_backend->progress         (), 0.5);
    QCOMPARE(_backend->outputActive     (), WAbstractBackend::OutputAudio);
    QCOMPARE(_backend->qualityActive    (), WAbstractBackend::Quality720);
    QCOMPARE(_backend->contextId        (), QString("b"));
    QCOMPARE(_backend->ambient          (), QString("a"));
    QCOMPARE(_backend->chapters ().count(), 1);
    QCOMPARE(_backend->subtitles().count(), 1);

    _hook->setEnded(true);

    QVERIFY(_backend->hasEnded());
}

void TestAbstractHook::backend()
{
    _backend->image = QImage(4, 2, QImage::Format_RGB32);

    WBackendOutput output("a");

    WBackendFrame frame;

    QVERIFY(_hook->backendSetSource("a", NULL));

    QVERIFY(_hook->backendPlay  ());
    QVERIFY(_hook->backendPause ());
    QVERIFY(_hook->backendStop  ());
    QVERIFY(_hook->backendDelete());

    _hook->backendSetVolume       (0.5);
    _hook->backendSeek            (10);
    _hook->backendSetSpeed        (2.0);
    _hook->backendSetOutput       (WAbstractBackend::OutputAudio);
    _hook->backendSetQuality      (WAbstractBackend::Quality144);
    _hook->backendSetSourceMode   (WAbstractBackend::SourceSafe);
    _hook->backendSetFillMode     (WAbstractBackend::Stretch);
    _hook->backendSetVideo        (1);
    _hook->backendSetAudio        (2);
    _hook->backendSetScanOutput   (true);
    _hook->backendSetCurrentOutput(&output);
    _hook->backendSetAdjust       (WBackendAdjust());
    _hook->backendSetSize         (QSizeF(10, 10));
    _hook->backendSynchronize     (&frame);
    _hook->backendDrawFrame       (NULL, QRect());
    _hook->backendUpdateFrame     ();

    QCOMPARE(_backend->text(), QString("source:a play pause stop volume:0.5 seek:10 speed:2"
                                       " output:3 quality:1 mode:1 fillMode:0 video:1 audio:2"
                                       " scan:1 current:a adjust:0 size:10 synchronize draw"
                                       " update"));

    QCOMPARE(_hook->backendGetFrame    ().width(), 4);
    QCOMPARE(_hook->backendGetFrameGray().width(), 4);

    QCOMPARE(_hook->backendRect().width(), 4.0);
}

//-------------------------------------------------------------------------------------------------

void TestAbstractHook::filterActive()
{
    QSignalSpy spy(_hook, SIGNAL(filterActiveChanged()));

    for (int i = 0; i < 2; i++) _hook->setFilterActive(true);

    QVERIFY(_hook->filterActive());

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->filter(), static_cast<WBackendFilter *> (_hook));

    _hook->setFilterActive(false);

    QVERIFY(_backend->filter() == NULL);

    QCOMPARE(spy.count(), 2);
}

void TestAbstractHook::filterDeleted()
{
    _hook->setFilterActive(true);

    delete _hook;

    QVERIFY(_backend->filter() == NULL);

    // NOTE: The backend is deleted first in cleanup.
    _hook = new HookDefault(_backend);

    _hook->setFilterActive(true);
}

W_TEST(TestAbstractHook)

#include "TestAbstractHook.moc"
