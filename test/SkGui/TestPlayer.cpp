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
#include <WAbstractHook>
#include <WBroadcastClient>
#include <WBroadcastServer>
#include <WControllerApplication>
#include <WControllerPlaylist>
#include <WLibraryFolder>
#include <WPlayer>
#include <WTabsTrack>
#include <WTabTrack>
#include <WZipper>

// Test includes
#include <Test.h>
#include "TestPlayerBackend.h"

//-------------------------------------------------------------------------------------------------
// HookPlayer
//-------------------------------------------------------------------------------------------------

// NOTE: This hook plays the 'hook' urls.
class HookPlayer : public WAbstractHook
{
public:
    HookPlayer(WAbstractBackend * backend) : WAbstractHook(backend)
    {
        active = true;
    }

public: // WAbstractHook reimplementation
    /* virtual */ QString source() const { return url; }

    /* virtual */ void loadSource(const QString & url, int, int, const WMediaReply *)
    {
        calls.append("source:" + url);

        this->url = url;

        emit sourceChanged();
    }

    /* virtual */ void play()
    {
        calls.append("play");

        setState(WAbstractBackend::StatePlaying);
    }

    /* virtual */ void clear()
    {
        calls.append("clear");

        url = QString();

        setState(WAbstractBackend::StateStopped);
    }

    void update()
    {
        emit hookUpdated();
    }

protected: // WAbstractHook implementation
    /* virtual */ bool hookCheck(const QString & url)
    {
        return (active && url.startsWith("hook"));
    }

public: // Variables
    QStringList calls;

    QString url;

    bool active;
};

//-------------------------------------------------------------------------------------------------
// TestPlayer
//-------------------------------------------------------------------------------------------------

class TestPlayer : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void settings       ();
    void settingsBackend();

    void backend();

    void source  ();
    void playback();
    void replies ();
    void data    ();
    void error   ();

    void pauseTimeout();

    void playlist         ();
    void playlistFolder   ();
    void playlistDestroyed();

    void nextTrack();

    void repeat_data();
    void repeat     ();

    void ended_data();
    void ended     ();

    void shuffle      ();
    void shuffleAll   ();
    void shuffleTab   ();
    void shuffleTracks();
    void shufflePlaylist();

    void tabs         ();
    void tabsHighlight();
    void tabsPause    ();
    void tabsTime     ();
    void tabsShot     ();
    void tabsRepeat   ();
    void tabsReload   ();
    void tabsDestroyed();

    void hooks       ();
    void hookPlaying ();
    void hookUpdated ();
    void hookDeleted ();

    void messages      ();
    void messagesSource();
    void messagesTab   ();

    void server();

private: // Functions
    void message(WBroadcastMessage::Type type, const QString & text = QString());

private: // Variables
    WPlayer * _player;

    TestPlayerBackend * _backend;

    WPlaylist * _playlist;

    WBroadcastServer * _server;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: The server stays offline, we only send its signal.
void TestPlayer::message(WBroadcastMessage::Type type, const QString & text)
{
    QStringList parameters;

    if (text.isNull() == false) parameters = text.split(',');

    emit _server->message(WBroadcastMessage(type, parameters));
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestPlayer::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    sk->setName("Test");

    // NOTE: Every url is a query when this is empty.
    sk->setApplicationUrl("http://app.gg");
}

void TestPlayer::init()
{
    _player = new WPlayer;

    _backend = new TestPlayerBackend;

    _playlist = new WPlaylist;

    _playlist->addSources("a\nb\nc\nd");

    _server = new WBroadcastServer(0);
}

void TestPlayer::cleanup()
{
    // NOTE: The player can be the parent of the playlist.
    delete _playlist;

    // NOTE: The player deletes its backend.
    if (_player == NULL || _player->backend() == NULL) delete _backend;

    delete _player;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::create()
{
    QCOMPARE(_player->state    (), WAbstractBackend::StateStopped);
    QCOMPARE(_player->stateLoad(), WAbstractBackend::StateLoadDefault);

    QCOMPARE(_player->output       (), WAbstractBackend::OutputMedia);
    QCOMPARE(_player->outputActive (), WAbstractBackend::OutputNone);
    QCOMPARE(_player->quality      (), WAbstractBackend::QualityDefault);
    QCOMPARE(_player->qualityActive(), WAbstractBackend::QualityDefault);
    QCOMPARE(_player->sourceMode   (), WAbstractBackend::SourceDefault);
    QCOMPARE(_player->fillMode     (), WAbstractBackend::PreserveAspectFit);
    QCOMPARE(_player->outputType   (), WAbstractBackend::OutputDefault);

    QCOMPARE(_player->repeat    (), WPlayer::RepeatNone);
    QCOMPARE(_player->trackType (), WTrack::Track);
    QCOMPARE(_player->trackState(), WTrack::Default);

    QCOMPARE(_player->currentTime     (), -1);
    QCOMPARE(_player->duration        (), -1);
    QCOMPARE(_player->trackVideo      (), -1);
    QCOMPARE(_player->trackAudio      (), -1);
    QCOMPARE(_player->pauseTimeout    (), -1);
    QCOMPARE(_player->count           (), -1);
    QCOMPARE(_player->trackCurrentTime(), -1);
    QCOMPARE(_player->trackDuration   (), -1);
    QCOMPARE(_player->trackIndex      (), -1);
    QCOMPARE(_player->tabIndex        (), -1);
    QCOMPARE(_player->countVideos     (), 0);
    QCOMPARE(_player->countAudios     (), 0);
    QCOMPARE(_player->countOutputs    (), 0);
    QCOMPARE(_player->currentOutput   (), 0);

    QCOMPARE(_player->progress (), 0.0);
    QCOMPARE(_player->frameRate(), 0.0);
    QCOMPARE(_player->speed    (), 1.0);
    QCOMPARE(_player->volume   (), 1.0);

    QVERIFY(_player->backend () == NULL);
    QVERIFY(_player->server  () == NULL);
    QVERIFY(_player->playlist() == NULL);
    QVERIFY(_player->tabs    () == NULL);
    QVERIFY(_player->tab     () == NULL);

    QVERIFY(_player->isStopped     ());
    QVERIFY(_player->trackIsDefault());

    QVERIFY(_player->isPlaying         () == false);
    QVERIFY(_player->isPaused          () == false);
    QVERIFY(_player->isLoading         () == false);
    QVERIFY(_player->isDefault         () == false);
    QVERIFY(_player->isStarting        () == false);
    QVERIFY(_player->isResuming        () == false);
    QVERIFY(_player->isBuffering       () == false);
    QVERIFY(_player->isVideo           () == false);
    QVERIFY(_player->isAudio           () == false);
    QVERIFY(_player->isVbml            () == false);
    QVERIFY(_player->isLive            () == false);
    QVERIFY(_player->hasStarted        () == false);
    QVERIFY(_player->hasEnded          () == false);
    QVERIFY(_player->hasOutput         () == false);
    QVERIFY(_player->autoPlay          () == false);
    QVERIFY(_player->shuffle           () == false);
    QVERIFY(_player->scanOutput        () == false);
    QVERIFY(_player->videoTag          () == false);
    QVERIFY(_player->hasPreviousTrack  () == false);
    QVERIFY(_player->hasNextTrack      () == false);
    QVERIFY(_player->trackIsLive       () == false);
    QVERIFY(_player->trackIsHub        () == false);
    QVERIFY(_player->trackIsChannel    () == false);
    QVERIFY(_player->trackIsInteractive() == false);
    QVERIFY(_player->trackIsLite       () == false);
    QVERIFY(_player->trackIsLoading    () == false);
    QVERIFY(_player->trackIsLoaded     () == false);

    QVERIFY(_player->source       ().isEmpty());
    QVERIFY(_player->subtitle     ().isEmpty());
    QVERIFY(_player->outputName   ().isEmpty());
    QVERIFY(_player->context      ().isEmpty());
    QVERIFY(_player->contextId    ().isEmpty());
    QVERIFY(_player->ambient      ().isEmpty());
    QVERIFY(_player->chapters     ().isEmpty());
    QVERIFY(_player->subtitles    ().isEmpty());
    QVERIFY(_player->chaptersData ().isEmpty());
    QVERIFY(_player->subtitlesData().isEmpty());
    QVERIFY(_player->hooks        ().isEmpty());
    QVERIFY(_player->trackTitle   ().isEmpty());
    QVERIFY(_player->trackCover   ().isEmpty());
    QVERIFY(_player->toVbml       ().isEmpty());
    QVERIFY(_player->videoName   (0).isEmpty());
    QVERIFY(_player->audioName   (0).isEmpty());

    QVERIFY(_player->getFrame    ().isNull());
    QVERIFY(_player->getFrameGray().isNull());
    QVERIFY(_player->getRect     ().isNull());

    QVERIFY(_player->trackDate().isValid() == false);

    QCOMPARE(_player->idVideo   (0), -1);
    QCOMPARE(_player->idAudio   (0), -1);
    QCOMPARE(_player->indexVideo(0), -1);
    QCOMPARE(_player->indexAudio(0), -1);

    // NOTE: These do nothing without a backend.
    _player->play            ();
    _player->replay          ();
    _player->pause           ();
    _player->stop            ();
    _player->clear           ();
    _player->togglePlay      ();
    _player->seek            (10);
    _player->nextFrame       ();
    _player->updateFrame     ();
    _player->setPreviousTrack();
    _player->setNextTrack    ();
    _player->reloadSource    ();

    QVERIFY(_player->isStopped());
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::settings()
{
    QList<QSignalSpy *> spies;

    spies.append(new QSignalSpy(_player, SIGNAL(sourceChanged       ())));
    spies.append(new QSignalSpy(_player, SIGNAL(speedChanged        ())));
    spies.append(new QSignalSpy(_player, SIGNAL(volumeChanged       ())));
    spies.append(new QSignalSpy(_player, SIGNAL(autoPlayChanged     ())));
    spies.append(new QSignalSpy(_player, SIGNAL(shuffleChanged      ())));
    spies.append(new QSignalSpy(_player, SIGNAL(repeatChanged       ())));
    spies.append(new QSignalSpy(_player, SIGNAL(outputChanged       ())));
    spies.append(new QSignalSpy(_player, SIGNAL(qualityChanged      ())));
    spies.append(new QSignalSpy(_player, SIGNAL(sourceModeChanged   ())));
    spies.append(new QSignalSpy(_player, SIGNAL(fillModeChanged     ())));
    spies.append(new QSignalSpy(_player, SIGNAL(trackVideoChanged   ())));
    spies.append(new QSignalSpy(_player, SIGNAL(trackAudioChanged   ())));
    spies.append(new QSignalSpy(_player, SIGNAL(scanOutputChanged   ())));
    spies.append(new QSignalSpy(_player, SIGNAL(currentOutputChanged())));
    spies.append(new QSignalSpy(_player, SIGNAL(adjustChanged       ())));
    spies.append(new QSignalSpy(_player, SIGNAL(subtitleChanged     ())));
    spies.append(new QSignalSpy(_player, SIGNAL(pauseTimeoutChanged ())));
    spies.append(new QSignalSpy(_player, SIGNAL(videoTagChanged     ())));

    WBackendAdjust adjust;

    adjust.enable = true;

    for (int i = 0; i < 2; i++)
    {
        _player->setSource       ("a");
        _player->setSpeed        (2.0);
        _player->setVolume       (0.5);
        _player->setAutoPlay     (true);
        _player->setShuffle      (true);
        _player->setRepeat       (WPlayer::RepeatOne);
        _player->setOutput       (WAbstractBackend::OutputAudio);
        _player->setQuality      (WAbstractBackend::Quality720);
        _player->setSourceMode   (WAbstractBackend::SourceSafe);
        _player->setFillMode     (WAbstractBackend::Stretch);
        _player->setTrackVideo   (1);
        _player->setTrackAudio   (2);
        _player->setScanOutput   (true);
        _player->setCurrentOutput(1);
        _player->setAdjust       (adjust);
        _player->setSubtitle     ("b");
        _player->setPauseTimeout (1000);
        _player->setVideoTag     (true);
    }

    foreach (QSignalSpy * spy, spies)
    {
        QVERIFY2(spy->count() == 1, spy->signal().constData());
    }

    qDeleteAll(spies);

    _backend->addOutput(WBackendOutput("output"));

    _backend->text();

    // NOTE: The backend gets the settings of the player. The second time we get its settings.
    for (int i = 0; i < 2; i++)
    {
        QCOMPARE(_player->source       (), QString("a"));
        QCOMPARE(_player->speed        (), 2.0);
        QCOMPARE(_player->volume       (), 0.5);
        QCOMPARE(_player->output       (), WAbstractBackend::OutputAudio);
        QCOMPARE(_player->quality      (), WAbstractBackend::Quality720);
        QCOMPARE(_player->sourceMode   (), WAbstractBackend::SourceSafe);
        QCOMPARE(_player->fillMode     (), WAbstractBackend::Stretch);
        QCOMPARE(_player->trackVideo   (), 1);
        QCOMPARE(_player->trackAudio   (), 2);
        QCOMPARE(_player->currentOutput(), 1);
        QCOMPARE(_player->subtitle     (), QString("b"));

        QVERIFY(_player->adjust() == adjust);

        QVERIFY(_player->scanOutput());

        if (i == 0) QVERIFY(_player->applyBackend(_backend));
    }

    QVERIFY(_backend->repeat());

    QCOMPARE(_backend->text(), QString("speed:2 volume:0.5 output:3 quality:5 mode:1 fillMode:0"
                                       " video:1 audio:2 scan:1 current:output adjust:1"
                                       " source:a"));
}

void TestPlayer::settingsBackend()
{
    _player->setBackend(_backend);

    QSignalSpy spy(_player, SIGNAL(volumeChanged()));

    WBackendAdjust adjust;

    adjust.enable = true;

    for (int i = 0; i < 2; i++)
    {
        _player->setSpeed        (2.0);
        _player->setVolume       (0.5);
        _player->setRepeat       (WPlayer::RepeatOne);
        _player->setOutput       (WAbstractBackend::OutputAudio);
        _player->setQuality      (WAbstractBackend::Quality720);
        _player->setSourceMode   (WAbstractBackend::SourceSafe);
        _player->setFillMode     (WAbstractBackend::Stretch);
        _player->setTrackVideo   (1);
        _player->setTrackAudio   (2);
        _player->setScanOutput   (true);
        _player->setCurrentOutput(0);
        _player->setAdjust       (adjust);
        _player->setSubtitle     ("a");
    }

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->text(), QString("speed:2 volume:0.5 output:3 quality:5 mode:1 fillMode:0"
                                       " video:1 audio:2 scan:1 adjust:1"));

    QCOMPARE(_backend->subtitle(), QString("a"));

    QVERIFY(_backend->repeat());

    _player->setRepeat(WPlayer::RepeatNone);

    QVERIFY(_backend->repeat() == false);
}

void TestPlayer::backend()
{
    QSignalSpy spy(_player, SIGNAL(backendChanged()));

    QVERIFY(_player->applyBackend(NULL) == false);

    QVERIFY(_player->applyBackend(_backend));

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_player->backend(), _backend);

    QCOMPARE(_backend->player(), _player);

    QCOMPARE(_backend->parent(), _player);

    QTest::ignoreMessage(QtWarningMsg, "WPlayer::applyBackend: The backend is already set.");

    QVERIFY(_player->applyBackend(_backend) == false);

    // NOTE: A backend can stay alive to finish its work.
    QPointer<TestPlayerBackend> backend = _backend;

    _backend->result = false;

    delete _player;

    _player = NULL;

    QVERIFY(backend);

    QVERIFY(_backend->player() == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::source()
{
    _player->setBackend(_backend);

    QSignalSpy spy(_player, SIGNAL(sourceChanged()));

    for (int i = 0; i < 2; i++) _player->setSource("a.mp4");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_player->source(), QString("a.mp4"));

    QVERIFY(_player->isVideo());

    // NOTE: This stops using the playlist.
    _player->setPlaylist(_playlist);

    _player->setSource("b.mp3");

    QVERIFY(_player->playlist() == NULL);

    QVERIFY(_player->isAudio());

    _player->clear();

    QVERIFY(_player->source().isEmpty());

    QCOMPARE(_backend->text(), QString("source:a.mp4 source:b.mp3 source:"));
}

void TestPlayer::playback()
{
    _player->setBackend(_backend);

    _player->setSource("a");

    _backend->setDuration(1000);

    QSignalSpy spy(_player, SIGNAL(stateChanged()));

    _player->togglePlay();

    QVERIFY(_player->isPlaying ());
    QVERIFY(_player->hasStarted());

    _player->seek(10);

    QCOMPARE(_player->currentTime(), 10);

    _player->togglePlay();

    QVERIFY(_player->isPaused());

    _player->nextFrame();
    _player->replay   ();
    _player->pause    ();
    _player->play     ();

    // NOTE: The backend keeps playing when the source changes.
    _player->setSource("b");

    _player->stop();

    QVERIFY(_player->isStopped());

    QCOMPARE(spy.count(), 6);

    QCOMPARE(_backend->text(), QString("source:a play seek:10 pause next play pause play source:b"
                                       " stop"));
}

void TestPlayer::replies()
{
    _player->setBackend(_backend);

    QList<QSignalSpy *> spies;

    spies.append(new QSignalSpy(_player, SIGNAL(loaded              ())));
    spies.append(new QSignalSpy(_player, SIGNAL(vbmlChanged         ())));
    spies.append(new QSignalSpy(_player, SIGNAL(liveChanged         ())));
    spies.append(new QSignalSpy(_player, SIGNAL(startedChanged      ())));
    spies.append(new QSignalSpy(_player, SIGNAL(currentTimeChanged  ())));
    spies.append(new QSignalSpy(_player, SIGNAL(durationChanged     ())));
    spies.append(new QSignalSpy(_player, SIGNAL(progressChanged     ())));
    spies.append(new QSignalSpy(_player, SIGNAL(frameRateChanged    ())));
    spies.append(new QSignalSpy(_player, SIGNAL(outputActiveChanged ())));
    spies.append(new QSignalSpy(_player, SIGNAL(qualityActiveChanged())));
    spies.append(new QSignalSpy(_player, SIGNAL(contextChanged      ())));
    spies.append(new QSignalSpy(_player, SIGNAL(ambientChanged      ())));

    emit _backend->loaded();

    _backend->setVbml         (true);
    _backend->setLive         (true);
    _backend->setStarted      (true);
    _backend->setCurrentTime  (10);
    _backend->setDuration     (100);
    _backend->setProgress     (0.5);
    _backend->setFrameRate    (25.0);
    _backend->setOutputActive (WAbstractBackend::OutputAudio);
    _backend->setQualityActive(WAbstractBackend::Quality720);
    _backend->setContext      ("a", "b");
    _backend->setAmbient      ("c");

    foreach (QSignalSpy * spy, spies)
    {
        QVERIFY2(spy->count() == 1, spy->signal().constData());
    }

    qDeleteAll(spies);

    QVERIFY(_player->isVbml    ());
    QVERIFY(_player->isLive    ());
    QVERIFY(_player->hasStarted());

    QCOMPARE(_player->currentTime  (), 10);
    QCOMPARE(_player->duration     (), 100);
    QCOMPARE(_player->progress     (), 0.5);
    QCOMPARE(_player->frameRate    (), 25.0);
    QCOMPARE(_player->outputActive (), WAbstractBackend::OutputAudio);
    QCOMPARE(_player->qualityActive(), WAbstractBackend::Quality720);
    QCOMPARE(_player->context      (), QString("a"));
    QCOMPARE(_player->contextId    (), QString("b"));
    QCOMPARE(_player->ambient      (), QString("c"));

    QVERIFY(_player->isDefault());

    _backend->setStateLoad(WAbstractBackend::StateLoadStarting);

    QVERIFY(_player->isLoading ());
    QVERIFY(_player->isStarting());

    _backend->setStateLoad(WAbstractBackend::StateLoadResuming);

    QVERIFY(_player->isResuming());

    _backend->setStateLoad(WAbstractBackend::StateLoadBuffering);

    QVERIFY(_player->isBuffering());

    QCOMPARE(_player->stateLoad(), WAbstractBackend::StateLoadBuffering);
}

void TestPlayer::data()
{
    _player->setBackend(_backend);

    QSignalSpy spyVideos (_player, SIGNAL(videosChanged ()));
    QSignalSpy spyOutputs(_player, SIGNAL(outputsChanged()));

    _backend->applyTracks(QList<WBackendTrack>()
                          << WBackendTrack(1, WAbstractBackend::TrackVideo, "a")
                          << WBackendTrack(2, WAbstractBackend::TrackAudio, "b"), 1, 2);

    QCOMPARE(spyVideos.count(), 1);

    QCOMPARE(_player->countVideos(), 1);
    QCOMPARE(_player->countAudios(), 1);

    QCOMPARE(_player->idVideo(0), 1);
    QCOMPARE(_player->idAudio(0), 2);

    QCOMPARE(_player->indexVideo(1), 0);
    QCOMPARE(_player->indexAudio(2), 0);

    QCOMPARE(_player->videoName(1), QString("a"));
    QCOMPARE(_player->audioName(2), QString("b"));

    _backend->addOutput(WBackendOutput("output", WAbstractBackend::OutputChromecast));

    QCOMPARE(spyOutputs.count(), 1);

    QCOMPARE(_player->countOutputs(), 2);

    QVERIFY(_player->hasOutput() == false);

    _player->setCurrentOutput(1);

    QVERIFY(_player->hasOutput());

    QCOMPARE(_player->outputName(), QString("output"));

    _backend->setChapters(QList<WChapter>() << WChapter(20) << WChapter(10));

    QCOMPARE(_player->chapters().count(), 2);

    QCOMPARE(_player->chaptersData     ().first().toMap().value("time").toInt(), 10);
    QCOMPARE(_player->chaptersData(false).first().toMap().value("time").toInt(), 20);

    _backend->setSubtitles(QList<WSubtitle>() << WSubtitle("a", "b"));

    QCOMPARE(_player->subtitles().count(), 1);

    QCOMPARE(_player->subtitlesData().first().toMap().value("source").toString(), QString("a"));

    _backend->image = QImage(4, 2, QImage::Format_RGB32);

    _backend->text();

    QCOMPARE(_player->getFrame    ().width(), 4);
    QCOMPARE(_player->getFrameGray().width(), 4);
    QCOMPARE(_player->getRect     ().width(), 4.0);

    QCOMPARE(_backend->text(), QString("update"));

    // NOTE: This does nothing without a view.
    _backend->applyFrame();
}

void TestPlayer::error()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    tab->pushBookmark(WBookmarkTrack(WTrack("a")));

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    _player->play();

    _backend->setCurrentTime(100);

    QTest::ignoreMessage(QtWarningMsg, "WAbstractBackend::stopError: message.");

    _backend->stopError("message");

    QVERIFY(_player->isStopped());

    // NOTE: We save the time before the backend stops.
    QCOMPARE(tab->currentTime(), 100);

    QVERIFY(tab->player() == NULL);

    _player->play();

    QCOMPARE(tab->player(), _player);

    QCOMPARE(_player->currentTime(), 100);

    _player->setTabs(NULL);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::pauseTimeout()
{
    _player->setBackend(_backend);

    _player->setSource("a");

    _backend->setDuration(1000);

    _player->setPauseTimeout(1);

    _player->play ();
    _player->pause();

    QTRY_VERIFY(_player->isStopped());

    // NOTE: The player is stopped only when it stays paused.
    _player->play ();
    _player->pause();
    _player->play ();

    QTest::qWait(10);

    QVERIFY(_player->isPlaying());

    _player->setPauseTimeout(100000);

    _player->pause();

    _player->seek(10);

    _player->setPauseTimeout(1);

    QTRY_VERIFY(_player->isStopped());

    // FIXME: Removing the timeout during a pause stops the player, no application does it.
    _player->play ();

    _player->setPauseTimeout(100000);

    _player->pause();

    _player->setPauseTimeout(-1);

    QCOMPARE(_player->pauseTimeout(), -1);

    QVERIFY(_player->isPaused());
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::playlist()
{
    _player->setBackend(_backend);

    QSignalSpy spy     (_player, SIGNAL(playlistChanged    ()));
    QSignalSpy spyCount(_player, SIGNAL(countChanged       ()));
    QSignalSpy spyTrack(_player, SIGNAL(currentTrackUpdated()));

    for (int i = 0; i < 2; i++) _player->setPlaylist(_playlist);

    QCOMPARE(spy     .count(), 1);
    QCOMPARE(spyCount.count(), 1);

    QCOMPARE(_player->playlist(), _playlist);

    QCOMPARE(_playlist->parent(), _player);

    QCOMPARE(_player->count     (), 4);
    QCOMPARE(_player->trackIndex(), -1);

    QCOMPARE(_player->trackType (), WTrack::Track);
    QCOMPARE(_player->trackState(), WTrack::Default);

    WTrack track("e");

    track.setTitle   ("title");
    track.setCover   ("cover");
    track.setDuration(1000);
    track.setType    (WTrack::Live);

    _playlist->addTrack(track);

    QCOMPARE(spyCount.count(), 2);

    _playlist->setCurrentIndex(4);

    QVERIFY(spyTrack.count() > 0);

    QCOMPARE(_player->source       (), QString("e"));
    QCOMPARE(_player->duration     (), 1000);
    QCOMPARE(_player->trackIndex   (), 4);
    QCOMPARE(_player->trackDuration(), 1000);
    QCOMPARE(_player->trackTitle   (), QString("title"));
    QCOMPARE(_player->trackCover   (), QString("cover"));

    QVERIFY(_player->trackIsLive  ());
    QVERIFY(_player->trackIsLoaded());

    // NOTE: These come from the tab.
    QCOMPARE(_player->trackCurrentTime(), -1);

    QVERIFY(_player->trackDate().isValid() == false);

    // NOTE: The player keeps playing.
    _player->play();

    _playlist->setCurrentIndex(0);

    QVERIFY(_player->isPlaying());

    QCOMPARE(_backend->text(), QString("source:e play source:a"));

    _player->setPlaylist(NULL);

    QCOMPARE(_player->count(), -1);

    _playlist->setCurrentIndex(1);

    QCOMPARE(_player->source(), QString("a"));
}

void TestPlayer::playlistFolder()
{
    _player->setBackend(_backend);

    WLibraryFolder folderA;
    WLibraryFolder folderB;

    folderA.addNewItem(WLibraryItem::Playlist);
    folderB.addNewItem(WLibraryItem::Playlist);

    WPlaylist * playlistA = folderA.createLibraryItemAt(0)->toPlaylist();
    WPlaylist * playlistB = folderB.createLibraryItemAt(0)->toPlaylist();

    // NOTE: The folder shows the playlist that we are playing.
    _player->setPlaylist(playlistA);

    QCOMPARE(folderA.activeId(), playlistA->id());

    _player->setPlaylist(playlistB);

    QCOMPARE(folderA.activeId(), -1);
    QCOMPARE(folderB.activeId(), playlistB->id());

    _player->setPlaylist(NULL);

    QCOMPARE(folderB.activeId(), -1);
}

void TestPlayer::playlistDestroyed()
{
    _player->setBackend(_backend);

    WLibraryFolder * folder = new WLibraryFolder;

    folder->addNewItem(WLibraryItem::Playlist);

    WPlaylist * playlist = folder->createLibraryItemAt(0)->toPlaylist();

    playlist->addSources("a\nb");

    _player->setPlaylist(playlist);

    playlist->setCurrentIndex(0);

    _player->play();

    QSignalSpy spy(_player, SIGNAL(playlistChanged()));

    delete playlist;

    QCOMPARE(spy.count(), 1);

    QVERIFY(_player->playlist() == NULL);

    QVERIFY(_player->isPlaying());

    delete folder;

    _player->setPlaylist(_playlist);

    QCOMPARE(_player->count(), 4);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::nextTrack()
{
    _player->setBackend (_backend);
    _player->setPlaylist(_playlist);

    _playlist->setCurrentIndex(2);

    QVERIFY(_player->hasNextTrack    ());
    QVERIFY(_player->hasPreviousTrack());

    for (int i = 0; i < 2; i++) _player->setNextTrack();

    QCOMPARE(_player->source(), QString("d"));

    QVERIFY(_player->hasNextTrack() == false);

    for (int i = 0; i < 4; i++) _player->setPreviousTrack();

    QCOMPARE(_player->source(), QString("a"));

    QVERIFY(_player->hasPreviousTrack() == false);

    _player->setRepeat(WPlayer::RepeatAll);

    QVERIFY(_player->hasNextTrack    ());
    QVERIFY(_player->hasPreviousTrack());

    _player->setPreviousTrack();

    QCOMPARE(_player->source(), QString("d"));

    _player->setNextTrack();

    QCOMPARE(_player->source(), QString("a"));
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::repeat_data()
{
    QTest::addColumn<int>("repeat");
    QTest::addColumn<bool>("playlist");
    QTest::addColumn<int>("type");

    QTest::addColumn<bool>("result");

    // NOTE: The backend repeats a single track by itself.
    QTest::newRow("none")         << int(WPlayer::RepeatNone) << true  << int(WTrack::Track)
                                  << false;
    QTest::newRow("one")          << int(WPlayer::RepeatOne)  << true  << int(WTrack::Track)
                                  << true;
    QTest::newRow("all")          << int(WPlayer::RepeatAll)  << true  << int(WTrack::Track)
                                  << false;
    QTest::newRow("all no items") << int(WPlayer::RepeatAll)  << false << int(WTrack::Track)
                                  << true;
    QTest::newRow("hub")          << int(WPlayer::RepeatNone) << true  << int(WTrack::Hub)
                                  << true;
}

void TestPlayer::repeat()
{
    QFETCH(int, repeat);
    QFETCH(bool, playlist);
    QFETCH(int, type);

    WTrack track("e");

    track.setType(static_cast<WTrack::Type> (type));

    _playlist->addTrack(track);

    _playlist->setCurrentIndex(4);

    if (playlist) _player->setPlaylist(_playlist);

    _player->setRepeat(static_cast<WPlayer::Repeat> (repeat));

    _player->setBackend(_backend);

    QTEST(_backend->repeat(), "result");

    QCOMPARE(_player->trackIsHub(), type == WTrack::Hub);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::ended_data()
{
    QTest::addColumn<bool>("autoPlay");
    QTest::addColumn<int>("repeat");
    QTest::addColumn<int>("index");

    QTest::addColumn<QString>("source");
    QTest::addColumn<bool>("playing");

    int none = WPlayer::RepeatNone;
    int all  = WPlayer::RepeatAll;

    QTest::newRow("no autoPlay") << false << none << 0 << "a" << false;
    QTest::newRow("next")        << true  << none << 0 << "b" << true;
    QTest::newRow("last")        << true  << none << 3 << "d" << false;
    QTest::newRow("last repeat") << true  << all  << 3 << "a" << true;
}

void TestPlayer::ended()
{
    QFETCH(bool, autoPlay);
    QFETCH(int, repeat);
    QFETCH(int, index);
    QFETCH(bool, playing);

    _player->setBackend (_backend);
    _player->setPlaylist(_playlist);

    _player->setAutoPlay(autoPlay);
    _player->setRepeat  (static_cast<WPlayer::Repeat> (repeat));

    _playlist->setCurrentIndex(index);

    _player->play();

    QSignalSpy spy(_player, SIGNAL(ended()));

    _backend->setEnded(true);

    QTEST(_player->source(), "source");

    QCOMPARE(_player->isPlaying(), playing);

    QCOMPARE(spy.count(), int(playing == false));
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::shuffle()
{
    _player->setBackend (_backend);
    _player->setPlaylist(_playlist);

    _playlist->setCurrentIndex(1);

    QSignalSpy spy(_player, SIGNAL(shuffleChanged()));

    for (int i = 0; i < 2; i++) _player->setShuffle(true);

    QCOMPARE(spy.count(), 1);

    QStringList sources(_player->source());

    QVERIFY(_player->hasPreviousTrack() == false);

    // NOTE: Every track is played once.
    while (_player->hasNextTrack() && sources.count() < 10)
    {
        _player->setNextTrack();

        sources.append(_player->source());
    }

    QCOMPARE(sources.count(), 4);

    QCOMPARE(QSet<QString>(sources.begin(), sources.end()).count(), 4);

    _player->setNextTrack();

    QCOMPARE(_player->source(), sources.last());

    // NOTE: We go back in the same order.
    for (int i = 2; i >= 0; i--)
    {
        QVERIFY(_player->hasPreviousTrack());

        _player->setPreviousTrack();

        QCOMPARE(_player->source(), sources.at(i));
    }

    _player->setNextTrack();

    QCOMPARE(_player->source(), sources.at(1));

    // NOTE: Selecting a track starts again.
    _playlist->setCurrentIndex(_playlist->indexFromSource(sources.last()));

    QVERIFY(_player->hasPreviousTrack() == false);

    _player->setPreviousTrack();

    QVERIFY(_player->source() != sources.last());

    _player->setShuffle(false);

    _playlist->setCurrentIndex(0);

    QVERIFY(_player->hasPreviousTrack() == false);

    _player->setNextTrack();

    QCOMPARE(_player->source(), QString("b"));
}

void TestPlayer::shuffleAll()
{
    _player->setBackend(_backend);
    _player->setRepeat (WPlayer::RepeatAll);
    _player->setShuffle(true);

    // NOTE: These do nothing without a playlist.
    _player->setPreviousTrack();
    _player->setNextTrack    ();

    _player->setPlaylist(_playlist);

    // NOTE: These do nothing without a track.
    _player->setPreviousTrack();
    _player->setNextTrack    ();

    QCOMPARE(_player->trackIndex(), -1);

    _playlist->setCurrentIndex(0);

    QStringList sources(_player->source());

    for (int i = 0; i < 3; i++)
    {
        _player->setNextTrack();

        sources.append(_player->source());
    }

    // NOTE: The same order starts again.
    _player->setNextTrack();

    QCOMPARE(_player->source(), sources.first());

    _player->setPreviousTrack();

    QCOMPARE(_player->source(), sources.last());
}

void TestPlayer::shuffleTab()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    _playlist->setCurrentIndex(0);

    tab->setPlaylist(_playlist);

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);
    _player->setShuffle(true);

    QVERIFY(_player->hasNextTrack());

    QStringList sources(_player->source());

    for (int i = 0; i < 3; i++)
    {
        _player->setNextTrack();

        sources.append(_player->source());
    }

    QCOMPARE(QSet<QString>(sources.begin(), sources.end()).count(), 4);

    QVERIFY(_player->hasNextTrack() == false);

    _playlist->clearTracks();

    QVERIFY(_player->hasNextTrack    () == false);
    QVERIFY(_player->hasPreviousTrack() == false);

    _player->setTabs(NULL);
}

void TestPlayer::shuffleTracks()
{
    _playlist->setCurrentIndex(0);

    _player->setBackend (_backend);
    _player->setShuffle (true);
    _player->setPlaylist(_playlist);

    QVERIFY(_player->hasNextTrack());

    // NOTE: The tracks we remove are not played.
    _playlist->removeTracks(QList<int>() << 1 << 2);

    _player->setNextTrack();

    QCOMPARE(_player->source(), QString("d"));

    QVERIFY(_player->hasNextTrack() == false);

    // FIXME: Clearing the playlist or removing the current track crashes the player. The
    //        applications give their playlists to the tabs, not to the player.

    _playlist->addSources("e\nf\ng");

    _playlist->setCurrentIndex(0);

    QVERIFY(_player->hasNextTrack());

    // FIXME: The tracks that we add are not played, the player asks for them too early.
    _playlist->addSource("h");

    QStringList sources(_player->source());

    while (_player->hasNextTrack() && sources.count() < 10)
    {
        _player->setNextTrack();

        sources.append(_player->source());
    }

    QEXPECT_FAIL("", "Shuffle insert", Continue);

    QVERIFY(sources.contains("h"));
}

void TestPlayer::shufflePlaylist()
{
    WTabsTrack tabs;

    WTabTrack * tabA = tabs.addTab()->toTabTrack();
    WTabTrack * tabB = tabs.addTab()->toTabTrack();

    tabA->pushBookmark(WBookmarkTrack(WTrack("a")));
    tabB->pushBookmark(WBookmarkTrack(WTrack("b")));

    tabs.setCurrentIndex(0);

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    // NOTE: The application enables this only when it's playing.
    _player->play();
    _player->setShuffle(true);

    tabA->setPlaylist  (_playlist);
    tabA->setTrackIndex(1);

    QCOMPARE(_player->playlist(), _playlist);

    _player->stop();
    _player->setShuffle(false);

    tabs.setCurrentIndex(1);

    QVERIFY(_player->playlist() == NULL);

    _player->play();
    _player->setShuffle(true);

    QVERIFY(_player->hasNextTrack() == false);

    // NOTE: The player left this playlist.
    _playlist->addSource  ("e");
    _playlist->removeTrack(4);

    _player->stop();

    tabs.setCurrentIndex(0);

    QCOMPARE(_player->playlist(), _playlist);

    // NOTE: The player deletes its backend.
    delete _player;

    _player  = NULL;
    _backend = NULL;

    _playlist->addSource("e");

    QCOMPARE(_playlist->count(), 5);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::tabs()
{
    WTabsTrack tabs;

    WTabTrack * tabA = tabs.addTab()->toTabTrack();
    WTabTrack * tabB = tabs.addTab()->toTabTrack();

    WTrack track("a");

    track.setTitle   ("title");
    track.setCover   ("cover");
    track.setDuration(1000);
    track.setDate    (QDateTime::fromMSecsSinceEpoch(1000));

    tabA->pushBookmark(WBookmarkTrack(track));

    tabA->setSubtitle("subtitle");

    tabB->setPlaylist  (_playlist);
    tabB->setTrackIndex(1);

    tabs.setCurrentIndex(0);

    _player->setBackend(_backend);

    QSignalSpy spy     (_player, SIGNAL(tabsChanged    ()));
    QSignalSpy spyTab  (_player, SIGNAL(tabChanged     ()));
    QSignalSpy spyIndex(_player, SIGNAL(tabIndexChanged()));

    for (int i = 0; i < 2; i++) _player->setTabs(&tabs);

    QCOMPARE(spy   .count(), 1);
    QCOMPARE(spyTab.count(), 1);

    QCOMPARE(_player->tabs    (), &tabs);
    QCOMPARE(_player->tab     (), tabA);
    QCOMPARE(_player->tabIndex(), 0);

    QCOMPARE(tabA->player(), _player);

    QCOMPARE(_player->source       (), QString("a"));
    QCOMPARE(_player->trackTitle   (), QString("title"));
    QCOMPARE(_player->trackCover   (), QString("cover"));
    QCOMPARE(_player->trackDuration(), 1000);
    QCOMPARE(_player->trackDate    (), track.date());
    QCOMPARE(_player->subtitle     (), QString("subtitle"));

    QVERIFY(_player->trackIsLoaded());

    QVERIFY(_player->playlist() == NULL);

    QVERIFY(_player->toVbml().isEmpty() == false);

    // NOTE: The tab gets the new values.
    _player->setSubtitle("other");

    QCOMPARE(tabA->subtitle(), QString("other"));

    _backend->setDuration(2000);

    QCOMPARE(tabA->duration(), 2000);

    tabs.setCurrentIndex(1);

    QCOMPARE(spyTab  .count(), 2);
    QCOMPARE(spyIndex.count(), 1);

    QCOMPARE(_player->tab       (), tabB);
    QCOMPARE(_player->tabIndex  (), 1);
    QCOMPARE(_player->playlist  (), _playlist);
    QCOMPARE(_player->source    (), QString("b"));
    QCOMPARE(_player->count     (), 4);
    QCOMPARE(_player->trackIndex(), 1);

    QVERIFY(_player->subtitle().isEmpty());

    QVERIFY(tabA->player() == NULL);

    _player->setNextTrack();

    QCOMPARE(_player->source(), QString("c"));

    QVERIFY(_player->hasNextTrack    ());
    QVERIFY(_player->hasPreviousTrack());

    for (int i = 0; i < 2; i++) _player->setPreviousTrack();

    QCOMPARE(_player->source(), QString("a"));

    _player->setRepeat(WPlayer::RepeatAll);

    _player->setPreviousTrack();

    QCOMPARE(_player->source(), QString("d"));

    _player->setNextTrack();

    QCOMPARE(_player->source(), QString("a"));

    tabB->clearBookmarks();

    QVERIFY(_player->source().isEmpty());

    QVERIFY(_player->playlist() == NULL);

    _player->setTabs(NULL);

    QVERIFY(_player->tab() == NULL);

    QCOMPARE(_player->tabIndex(), -1);
}

void TestPlayer::tabsHighlight()
{
    WTabsTrack tabs;

    WTabTrack * tabA = tabs.addTab()->toTabTrack();
    WTabTrack * tabB = tabs.addTab()->toTabTrack();

    tabA->pushBookmark(WBookmarkTrack(WTrack("a")));
    tabB->pushBookmark(WBookmarkTrack(WTrack("b")));

    tabs.setCurrentIndex(0);

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    _player->play();

    QVERIFY(tabA->stackEnabled());

    // NOTE: The player keeps playing the first tab.
    tabs.setCurrentIndex(1);

    QCOMPARE(tabs.highlightedTab(), tabA);

    QCOMPARE(_player->tab     (), tabA);
    QCOMPARE(_player->tabIndex(), 0);
    QCOMPARE(_player->source  (), QString("a"));

    // NOTE: Coming back to it.
    tabs.setCurrentIndex(0);

    QVERIFY(tabs.highlightedTab() == NULL);

    QCOMPARE(_player->tab(), tabA);

    tabs.setCurrentIndex(1);

    // NOTE: This plays the current tab.
    tabs.setHighlightedTab(NULL);

    QCOMPARE(_player->tab   (), tabB);
    QCOMPARE(_player->source(), QString("b"));

    QVERIFY(_player->isPlaying());

    tabs.setCurrentIndex(0);

    _player->stop();

    QVERIFY(tabs.highlightedTab() == NULL);

    QCOMPARE(_player->tab(), tabA);

    QVERIFY(tabB->stackEnabled() == false);

    _player->updateHighlightedTab();

    QCOMPARE(_player->tab(), tabA);

    _player->setTabs(NULL);
}

void TestPlayer::tabsPause()
{
    WTabsTrack tabs;

    WTabTrack * tabA = tabs.addTab()->toTabTrack();
    WTabTrack * tabB = tabs.addTab()->toTabTrack();

    tabA->pushBookmark(WBookmarkTrack(WTrack("a")));
    tabB->pushBookmark(WBookmarkTrack(WTrack("b")));

    tabs.setCurrentIndex(0);

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    _player->play();

    _backend->setCurrentTime(100);

    tabs.setCurrentIndex(1);

    // NOTE: Pausing the first tab stops it and goes to the current tab.
    _player->pause();

    QVERIFY(_player->isStopped());

    QCOMPARE(_player->tab(), tabB);

    QCOMPARE(tabA->currentTime(), 100);

    // NOTE: A tab that has a time is played right away.
    _player->play();

    tabs.setCurrentIndex(0);

    QCOMPARE(_player->tab(), tabA);

    QCOMPARE(_player->currentTime(), 100);

    // NOTE: The timeout keeps the time.
    _player->setPauseTimeout(1);

    _backend->setDuration   (1000);
    _backend->setCurrentTime(200);

    _player->pause();

    QTRY_VERIFY(_player->isStopped());

    QCOMPARE(tabA->currentTime(), 200);

    _player->setTabs(NULL);
}

void TestPlayer::tabsTime()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    tab->pushBookmark(WBookmarkTrack(WTrack("a")));

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    _backend->setDuration(1000);

    _player->play();

    _backend->setCurrentTime(100);

    // NOTE: The time is saved in the tab.
    _player->stop();

    QCOMPARE(tab->currentTime(), 100);

    QCOMPARE(_player->trackCurrentTime(), 100);

    QCOMPARE(_player->currentTime(), -1);

    _player->play();

    QCOMPARE(_player->currentTime(), 100);

    _player->stop  ();
    _player->replay();

    QCOMPARE(tab->player(), _player);

    QCOMPARE(_player->currentTime(), -1);

    // NOTE: A live stream has no time.
    _backend->setLive       (true);
    _backend->setCurrentTime(200);

    _player->stop();

    QCOMPARE(tab->currentTime(), 0);

    _player->setTabs(NULL);
}

void TestPlayer::tabsShot()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    WTrack track("a");

    track.setCover("cover");

    tab->pushBookmark(WBookmarkTrack(track));

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    _backend->image = QImage(4, 2160, QImage::Format_RGB32);

    _backend->image.fill(Qt::red);

    _player->play();

    _backend->setCurrentTime(100);

    _player->stop();

    QVERIFY(tab->videoShot().startsWith("image://"));

    QVERIFY(tab->coverShot() == tab->videoShot());

    // NOTE: An audio track shows its cover.
    _player->play();

    _backend->setOutputActive(WAbstractBackend::OutputAudio);

    _player->stop();

    QCOMPARE(tab->videoShot(), QString("cover"));

    tab->clearBookmarks();

    _player->setTabs(NULL);
}

void TestPlayer::tabsRepeat()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    WTrack track("a");

    track.setType(WTrack::Hub);

    tab->pushBookmark(WBookmarkTrack(track));

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    QVERIFY(_player->trackIsHub());

    QVERIFY(_backend->repeat());

    tab->pushBookmark(WBookmarkTrack(WTrack("b")));

    QVERIFY(_backend->repeat() == false);

    _player->setTabs(NULL);
}

void TestPlayer::tabsReload()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    tab->pushBookmark(WBookmarkTrack(WTrack("a")));

    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    // NOTE: The bookmark source is loaded again when the context changed the source.
    _backend->setContext("b", QString());

    QCOMPARE(_player->source(), QString("a#ctx=b"));

    _player->reloadSource();

    QCOMPARE(_player->source(), QString("a"));

    tab->clearBookmarks();

    _player->reloadSource();

    QVERIFY(_player->source().isEmpty());

    _player->setTabs(NULL);
}

void TestPlayer::tabsDestroyed()
{
    WTabsTrack * tabs = new WTabsTrack;

    WTabTrack * tabA = tabs->addTab()->toTabTrack();
    WTabTrack * tabB = tabs->addTab()->toTabTrack();

    tabA->pushBookmark(WBookmarkTrack(WTrack("a")));
    tabB->pushBookmark(WBookmarkTrack(WTrack("b")));

    tabs->setCurrentIndex(0);

    _player->setBackend(_backend);
    _player->setTabs   (tabs);

    _player->play();

    tabs->setCurrentIndex(1);

    // NOTE: Closing the tab that we are playing.
    tabs->deleteAt(0);

    QTRY_VERIFY(_player->isStopped());

    QCOMPARE(_player->tab   (), tabB);
    QCOMPARE(_player->source(), QString("b"));

    QSignalSpy spy(_player, SIGNAL(tabsChanged()));

    _player->play();

    delete tabs;

    QCOMPARE(spy.count(), 1);

    QVERIFY(_player->tabs() == NULL);
    QVERIFY(_player->tab () == NULL);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::hooks()
{
    QTest::ignoreMessage(QtWarningMsg, "WPlayer::setHooks: The backend is not set.");

    _player->setHooks(QList<WAbstractHook *>());

    _player->setBackend(_backend);

    HookPlayer * hook = new HookPlayer(_backend);

    QList<WAbstractHook *> list;

    list.append(hook);

    QSignalSpy spy(_player, SIGNAL(hooksChanged()));

    _player->setHooks(list);

    QTest::ignoreMessage(QtWarningMsg, "WPlayer::setHooks: Hooks are already set.");

    _player->setHooks(list);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_player->hooks(), list);

    QSignalSpy spySource(_player, SIGNAL(sourceChanged()));

    _player->setSource("a");

    QCOMPARE(_backend->text(), QString("source:a"));

    _player->setSource("hook:a");

    // NOTE: We clear the backend before playing with the hook.
    QCOMPARE(_backend->text(), QString("source:"));

    QCOMPARE(hook->calls, QStringList() << "source:hook:a");

    QCOMPARE(_player->source(), QString("hook:a"));

    hook->calls.clear();

    _player->setSource("b");

    QCOMPARE(_backend->text(), QString("source:b"));

    QCOMPARE(hook->calls, QStringList() << "clear");

    QCOMPARE(_player->source(), QString("b"));

    // NOTE: Clearing the backend sends a signal too.
    QCOMPARE(spySource.count(), 4);
}

void TestPlayer::hookPlaying()
{
    _player->setBackend(_backend);

    HookPlayer * hook = new HookPlayer(_backend);

    _player->setHooks(QList<WAbstractHook *>() << hook);

    WTabsTrack tabs;

    WTabTrack * tabA = tabs.addTab()->toTabTrack();
    WTabTrack * tabB = tabs.addTab()->toTabTrack();

    tabA->pushBookmark(WBookmarkTrack(WTrack("a")));
    tabB->pushBookmark(WBookmarkTrack(WTrack("b")));

    tabs.setCurrentIndex(0);

    _player->setTabs(&tabs);

    _player->play();

    tabs.setCurrentIndex(1);

    // NOTE: Going to another backend keeps the state and the highlighted tab. We save a frame of
    //       the last source.
    tabA->pushBookmark(WBookmarkTrack(WTrack("hook:a")));

    QCOMPARE(_backend->text(), QString("source:a play update stop source:"));

    QCOMPARE(hook->calls, QStringList() << "source:hook:a" << "play");

    QVERIFY(_player->isPlaying());

    QCOMPARE(tabs.highlightedTab(), tabA);

    _player->setTabs(NULL);
}

void TestPlayer::hookUpdated()
{
    _player->setBackend(_backend);

    HookPlayer * hook = new HookPlayer(_backend);

    hook->active = false;

    _player->setHooks(QList<WAbstractHook *>() << hook);

    _player->setSource("hook:a");

    _player->play();

    // NOTE: Nothing changed.
    hook->update();

    QCOMPARE(_backend->text(), QString("source:hook:a play"));

    // NOTE: The hook takes the current source.
    hook->active = true;

    hook->update();

    QCOMPARE(_backend->text(), QString("stop source:"));

    QCOMPARE(hook->calls, QStringList() << "source:hook:a" << "play");

    QVERIFY(_player->isPlaying());

    hook->active = false;

    hook->update();

    QCOMPARE(_backend->text(), QString("source:hook:a play"));
}

void TestPlayer::hookDeleted()
{
    _player->setBackend(_backend);

    HookPlayer * hook = new HookPlayer(_backend);

    _player->setHooks(QList<WAbstractHook *>() << hook);

    _player->setSource("hook:a");

    QSignalSpy spy(_player, SIGNAL(hooksChanged()));

    delete hook;

    QCOMPARE(spy.count(), 1);

    QVERIFY(_player->hooks().isEmpty());

    _player->setSource("hook:b");

    QCOMPARE(_backend->text(), QString("source:hook:b"));
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::messages()
{
    QSignalSpy spy(_player, SIGNAL(serverChanged()));

    _player->setServer(NULL);
    _player->setServer(_server);

    QTest::ignoreMessage(QtWarningMsg, "WPlayer::setServer: The server is already set.");

    _player->setServer(_server);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_player->server(), _server);

    _player->setBackend(_backend);

    _player->setSource("a");

    _backend->setDuration(1000);

    _backend->text();

    message(WBroadcastMessage::PLAY);
    message(WBroadcastMessage::SEEK, "10");
    message(WBroadcastMessage::PAUSE);
    message(WBroadcastMessage::REPLAY);
    message(WBroadcastMessage::STOP);

    QCOMPARE(_backend->text(), QString("play seek:10 pause play stop"));

    message(WBroadcastMessage::OUTPUT,   "audio");
    message(WBroadcastMessage::QUALITY,  "720");
    message(WBroadcastMessage::MODE,     "safe");
    message(WBroadcastMessage::FILLMODE, "stretch");
    message(WBroadcastMessage::SPEED,    "2");
    message(WBroadcastMessage::VIDEO,    "1");
    message(WBroadcastMessage::AUDIO,    "2");
    message(WBroadcastMessage::ADJUST,   "1,1,1,0,1,1");
    message(WBroadcastMessage::VOLUME,   "0.5");

    QCOMPARE(_backend->text(), QString("output:3 quality:5 mode:1 fillMode:0 speed:2 video:1"
                                       " audio:2 adjust:1 volume:0.5"));

    message(WBroadcastMessage::SUBTITLE, "a");
    message(WBroadcastMessage::VIDEOTAG, "1");

    QCOMPARE(_player->subtitle(), QString("a"));

    QVERIFY(_player->videoTag());

    QSignalSpy spyCache(_player, SIGNAL(clearCache()));

    message(WBroadcastMessage::CLEAR);

    QCOMPARE(spyCache.count(), 1);

    // NOTE: These do nothing without a view.
    message(WBroadcastMessage::SCREEN,     "0");
    message(WBroadcastMessage::FULLSCREEN, "1");
}

void TestPlayer::messagesSource()
{
    _player->setServer(_server);

    message(WBroadcastMessage::SOURCE, "a,-1,-1");

    QCOMPARE(_player->source(), QString("a"));

    _player->setBackend (_backend);
    _player->setPlaylist(_playlist);

    message(WBroadcastMessage::SOURCE, "b,1000,10");

    QVERIFY(_player->playlist() == NULL);

    QCOMPARE(_player->source     (), QString("b"));
    QCOMPARE(_player->duration   (), 1000);
    QCOMPARE(_player->currentTime(), 10);

    // NOTE: The same source changes the time.
    message(WBroadcastMessage::SOURCE, "b,1000,20");

    QCOMPARE(_player->currentTime(), 20);

    message(WBroadcastMessage::SOURCE, ",-1,-1");

    QVERIFY(_player->source().isEmpty());

    QCOMPARE(_backend->text(), QString("source:a source:b source:"));
}

void TestPlayer::messagesTab()
{
    WTabsTrack tabs;

    WTabTrack * tab = tabs.addTab()->toTabTrack();

    _player->setServer (_server);
    _player->setBackend(_backend);
    _player->setTabs   (&tabs);

    message(WBroadcastMessage::SUBTITLE, "subtitle");
    message(WBroadcastMessage::SOURCE,   "a,1000,10");

    QCOMPARE(tab->source     (), QString("a"));
    QCOMPARE(tab->duration   (), 1000);
    QCOMPARE(tab->currentTime(), 10);
    QCOMPARE(tab->subtitle   (), QString("subtitle"));

    QCOMPARE(_player->source     (), QString("a"));
    QCOMPARE(_player->currentTime(), 10);
    QCOMPARE(_player->count      (), 1);

    message(WBroadcastMessage::PLAY);

    message(WBroadcastMessage::SOURCE, "b,2000,20");

    // NOTE: Only the last track stays in the playlist.
    QCOMPARE(_player->source     (), QString("b"));
    QCOMPARE(_player->currentTime(), 20);
    QCOMPARE(_player->count      (), 1);

    QVERIFY(_player->isPlaying());

    WTrack track("c");

    track.setTitle("title");

    message(WBroadcastMessage::SOURCE, "vbml:" +
            WZipper::compressBase64(track.toVbml().toUtf8()) + ",-1,-1");

    QCOMPARE(tab->source(), QString("c"));
    QCOMPARE(tab->title (), QString("title"));

    message(WBroadcastMessage::SOURCE, ",-1,-1");

    QVERIFY(_player->source().isEmpty());

    _player->setTabs(NULL);
}

//-------------------------------------------------------------------------------------------------

void TestPlayer::server()
{
#ifdef Q_OS_WIN
    // NOTE: The server listens on every address, so Windows asks the user to allow it.
    if (qEnvironmentVariableIsSet("CI") == false) QSKIP("This only runs on the CI");
#endif

    // NOTE: We look for a free port.
    QTcpServer tcpServer;

    tcpServer.listen(QHostAddress::LocalHost);

    int port = tcpServer.serverPort();

    tcpServer.close();

    delete _server;

    _server = new WBroadcastServer(port);

    _server->start();

    _player->setBackend(_backend);
    _player->setServer (_server);

    _player->setSource("a");

    _player->play();

    WBroadcastClient client;

    QStringList replies;

    connect(&client, &WBroadcastClient::reply, this, [&replies](const WBroadcastReply & reply)
    {
        replies.append(WBroadcastReply::typeToString(reply.type) + ':'
                       + reply.parameters.join(','));
    });

    // NOTE: The server starts in a thread, so the first connection can be refused.
    for (int i = 0; i < 50 && client.isConnected() == false; i++)
    {
        client.connectToHost("connect/127.0.0.1:" + QString::number(port));

        QTest::qWaitFor([&client]() { return client.isConnected(); }, 100);
    }

    // NOTE: A new connection stops the player and gets its settings.
    QTRY_VERIFY(_server->isConnected());

    QVERIFY(_player->isStopped());

    QTRY_VERIFY(replies.contains("CLEAR:"));

    QVERIFY(replies.contains("VOLUME:1"));
    QVERIFY(replies.contains("VIDEOTAG:0"));

    client.sendMessage(WBroadcastMessage::SOURCE, QStringList() << "b" << "1000" << "10");
    client.sendMessage(WBroadcastMessage::PLAY);

    QTRY_VERIFY(_player->isPlaying());

    QTRY_VERIFY(replies.contains("STATE:playing"));

    QVERIFY(replies.contains("SOURCE:b"));
    QVERIFY(replies.contains("DURATION:1000"));
    QVERIFY(replies.contains("TIME:10"));
    QVERIFY(replies.contains("STARTED:1"));

    _backend->setStateLoad    (WAbstractBackend::StateLoadBuffering);
    _backend->setVbml         (true);
    _backend->setLive         (true);
    _backend->setProgress     (0.5);
    _backend->setOutputActive (WAbstractBackend::OutputAudio);
    _backend->setQualityActive(WAbstractBackend::Quality720);
    _backend->setContext      ("a", "b");
    _backend->setAmbient      ("c");

    _backend->applyTracks(QList<WBackendTrack>()
                          << WBackendTrack(1, WAbstractBackend::TrackVideo, "a")
                          << WBackendTrack(2, WAbstractBackend::TrackAudio, "b"), 1, 2);

    _backend->setChapters (QList<WChapter> () << WChapter(20));
    _backend->setSubtitles(QList<WSubtitle>() << WSubtitle("a", "b"));

    _backend->setEnded(true);

    QTRY_VERIFY(replies.contains("ENDED:1"));

    QVERIFY(replies.contains("STATELOAD:buffering"));
    QVERIFY(replies.contains("VBML:1"));
    QVERIFY(replies.contains("LIVE:1"));
    QVERIFY(replies.contains("PROGRESS:0.5"));
    QVERIFY(replies.contains("OUTPUT:audio"));
    QVERIFY(replies.contains("QUALITY:720"));
    QVERIFY(replies.contains("CONTEXT:a,b"));
    QVERIFY(replies.contains("AMBIENT:c"));
    QVERIFY(replies.contains("VIDEOS:1,1|video|a"));
    QVERIFY(replies.contains("AUDIOS:2,2|audio|b"));
    QVERIFY(replies.contains("CHAPTERS:20,,"));
    QVERIFY(replies.contains("SUBTITLES:a,b"));

    _player->play();

    client.disconnectHost();

    QTRY_VERIFY(_server->isConnected() == false);

    QVERIFY(_player->isStopped());

    // NOTE: Nothing is sent after the connection.
    _backend->setProgress(1.0);
}

W_TEST(TestPlayer)

#include "TestPlayer.moc"
