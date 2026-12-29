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
#include <WControllerPlaylist>

// Test includes
#include <Test.h>
#include "TestPlayerBackend.h"

//-------------------------------------------------------------------------------------------------
// OutputWatcher
//-------------------------------------------------------------------------------------------------

class OutputWatcher : public WBackendWatcher
{
protected: // WBackendWatcher reimplementation
    /* virtual */ void beginOutputInsert(int first, int last) { add("+", first, last); }
    /* virtual */ void endOutputInsert  ()                    { calls.append("+");     }

    /* virtual */ void beginOutputRemove(int first, int last) { add("-", first, last); }
    /* virtual */ void endOutputRemove  ()                    { calls.append("-");     }

    /* virtual */ void currentOutputChanged(int index) { calls.append(QString::number(index)); }

private: // Functions
    void add(const QString & text, int first, int last)
    {
        calls.append(text + QString::number(first) + ':' + QString::number(last));
    }

public: // Variables
    QStringList calls;
};

//-------------------------------------------------------------------------------------------------
// BackendFilter
//-------------------------------------------------------------------------------------------------

class BackendFilter : public WBackendFilter
{
public: // WBackendFilter reimplementation
    /* virtual */ void filterAddOutput(WBackendOutput * output) { output->label = "filter"; }

    /* virtual */ void filterCurrentTime(int * msec) { *msec += 1; }

    /* virtual */ void filterVolume(qreal * volume) { *volume = qMin(*volume, (qreal) 0.5); }

    /* virtual */ void filterContext(QString * context, QString *) { *context = "filter"; }

    /* virtual */ void filterChapters(QList<WChapter> * chapters) { chapters->clear(); }

    /* virtual */ void filterAmbient(QString * ambient) { *ambient = "filter"; }

    /* virtual */ void filterSubtitles(QList<WSubtitle> * subtitles) { subtitles->clear(); }
};

//-------------------------------------------------------------------------------------------------
// TestAbstractBackend
//-------------------------------------------------------------------------------------------------

class TestAbstractBackend : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void names ();
    void tracks();
    void adjust();

    void mediaFromQuality_data();
    void mediaFromQuality     ();

    void applyContext_data();
    void applyContext     ();

    void load   ();
    void play   ();
    void refused();
    void seek   ();
    void end    ();
    void error  ();

    void settings();
    void replies ();
    void context ();

    void applyTracks();

    void outputs      ();
    void outputRestore();

    void filter();
    void frame ();

    void deleteBackend();
    void deleteLater  ();

private: // Variables
    TestPlayerBackend * _backend;
};

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestAbstractBackend::init()
{
    _backend = new TestPlayerBackend;
}

void TestAbstractBackend::cleanup()
{
    delete _backend;
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::create()
{
    QCOMPARE(_backend->state    (), WAbstractBackend::StateStopped);
    QCOMPARE(_backend->stateLoad(), WAbstractBackend::StateLoadDefault);

    QCOMPARE(_backend->output       (), WAbstractBackend::OutputMedia);
    QCOMPARE(_backend->outputActive (), WAbstractBackend::OutputNone);
    QCOMPARE(_backend->quality      (), WAbstractBackend::QualityDefault);
    QCOMPARE(_backend->qualityActive(), WAbstractBackend::QualityDefault);
    QCOMPARE(_backend->sourceMode   (), WAbstractBackend::SourceDefault);
    QCOMPARE(_backend->fillMode     (), WAbstractBackend::PreserveAspectFit);

    QCOMPARE(_backend->currentTime(), -1);
    QCOMPARE(_backend->duration   (), -1);
    QCOMPARE(_backend->trackVideo (), -1);
    QCOMPARE(_backend->trackAudio (), -1);

    QCOMPARE(_backend->progress (), 0.0);
    QCOMPARE(_backend->frameRate(), 0.0);
    QCOMPARE(_backend->speed    (), 1.0);
    QCOMPARE(_backend->volume   (), 1.0);

    // NOTE: The first output is this computer.
    QCOMPARE(_backend->countOutputs (), 1);
    QCOMPARE(_backend->currentOutput(), 0);

    QCOMPARE(_backend->outputName(), QString("Default"));

    QCOMPARE(_backend->outputType(), WAbstractBackend::OutputDefault);

    QVERIFY(_backend->player() == NULL);
    QVERIFY(_backend->filter() == NULL);

    QVERIFY(_backend->source  ().isEmpty());
    QVERIFY(_backend->subtitle().isEmpty());

    QVERIFY(_backend->isStopped());
    QVERIFY(_backend->isDefault());

    QVERIFY(_backend->isPlaying    () == false);
    QVERIFY(_backend->isPaused     () == false);
    QVERIFY(_backend->isLoading    () == false);
    QVERIFY(_backend->isVbml       () == false);
    QVERIFY(_backend->isLive       () == false);
    QVERIFY(_backend->hasStarted   () == false);
    QVERIFY(_backend->hasEnded     () == false);
    QVERIFY(_backend->repeat       () == false);
    QVERIFY(_backend->scanOutput   () == false);
    QVERIFY(_backend->sourceIsAudio() == false);

    QVERIFY(_backend->calls.isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::names()
{
    typedef WAbstractBackend B;

    for (int i = B::StateStopped; i <= B::StatePaused; i++)
    {
        B::State state = static_cast<B::State> (i);

        QCOMPARE(B::stateFromString(B::stateToString(state)), state);
    }

    for (int i = B::StateLoadDefault; i <= B::StateLoadBuffering; i++)
    {
        B::StateLoad stateLoad = static_cast<B::StateLoad> (i);

        QCOMPARE(B::stateLoadFromString(B::stateLoadToString(stateLoad)), stateLoad);
    }

    for (int i = B::OutputNone; i <= B::OutputAudio; i++)
    {
        B::Output output = static_cast<B::Output> (i);

        QCOMPARE(B::outputFromString(B::outputToString(output)), output);
    }

    for (int i = B::QualityDefault; i <= B::Quality2160; i++)
    {
        B::Quality quality = static_cast<B::Quality> (i);

        QCOMPARE(B::qualityFromString(B::qualityToString(quality)), quality);
    }

    for (int i = B::SourceDefault; i <= B::SourceAudio; i++)
    {
        B::SourceMode mode = static_cast<B::SourceMode> (i);

        QCOMPARE(B::modeFromString(B::modeToString(mode)), mode);
    }

    for (int i = B::Stretch; i <= B::PreserveAspectCrop; i++)
    {
        B::FillMode fillMode = static_cast<B::FillMode> (i);

        QCOMPARE(B::fillModeFromString(B::fillModeToString(fillMode)), fillMode);
    }

    QCOMPARE(B::stateFromString    ("none"), B::StateStopped);
    QCOMPARE(B::stateLoadFromString("none"), B::StateLoadDefault);
    QCOMPARE(B::outputFromString   ("a"),    B::OutputMedia);
    QCOMPARE(B::qualityFromString  ("a"),    B::QualityDefault);
    QCOMPARE(B::modeFromString     ("a"),    B::SourceDefault);
    QCOMPARE(B::fillModeFromString ("a"),    B::PreserveAspectFit);
}

void TestAbstractBackend::tracks()
{
    WBackendTrack track(2, WAbstractBackend::TrackAudio, "French");

    QString string = WAbstractBackend::trackToString(track);

    QCOMPARE(string, QString("2|audio|French"));

    QVERIFY(WAbstractBackend::trackFromString(string) == track);

    QCOMPARE(WAbstractBackend::trackFromString("0|video|a").type, WAbstractBackend::TrackVideo);

    QVERIFY(WAbstractBackend::trackFromString("invalid") == WBackendTrack());

    // FIXME: The name can't have a separator.
    track.name = "a|b";

    string = WAbstractBackend::trackToString(track);

    QEXPECT_FAIL("", "Track separator", Continue);

    QVERIFY(WAbstractBackend::trackFromString(string) == track);
}

void TestAbstractBackend::adjust()
{
    WBackendAdjust adjust;

    QCOMPARE(adjust.toList(), QStringList() << "0" << "1" << "1" << "0" << "1" << "1");

    adjust.enable = true;

    adjust.contrast   = 0.5f;
    adjust.brightness = 1.5f;
    adjust.hue        = 90.0f;
    adjust.saturation = 2.0f;
    adjust.gamma      = 0.25f;

    QVERIFY(WBackendAdjust::fromList(adjust.toList()) == adjust);

    QVERIFY(adjust != WBackendAdjust());

    QVERIFY(WBackendAdjust::fromList(QStringList() << "1") == WBackendAdjust());
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::mediaFromQuality_data()
{
    QTest::addColumn<QStringList>("medias");
    QTest::addColumn<QString>("quality");

    QTest::addColumn<QString>("result");

    QStringList medias = QStringList() << "360" << "720" << "1080";

    QTest::newRow("same")    << medias        << "720"     << "720";
    QTest::newRow("lower")   << medias        << "480"     << "360";
    QTest::newRow("higher")  << medias        << "240"     << "360";
    QTest::newRow("highest") << medias        << "2160"    << "1080";
    QTest::newRow("default") << medias        << "default" << "360";
    QTest::newRow("empty")   << QStringList() << "720"     << "";
}

void TestAbstractBackend::mediaFromQuality()
{
    QFETCH(QStringList, medias);
    QFETCH(QString, quality);

    QHash<WAbstractBackend::Quality, QString> hash;

    foreach (const QString & media, medias)
    {
        hash.insert(WAbstractBackend::qualityFromString(media), media);
    }

    QTEST(WAbstractBackend::mediaFromQuality(hash, WAbstractBackend::qualityFromString(quality)),
          "result");
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::applyContext_data()
{
    QTest::addColumn<QString>("source");
    QTest::addColumn<QString>("context");
    QTest::addColumn<QString>("contextId");
    QTest::addColumn<int>("currentTime");

    QTest::addColumn<QString>("result");

    QTest::newRow("none")    << "http://a.gg" << ""  << ""  << -1   << "http://a.gg";
    QTest::newRow("context") << "http://a.gg" << "a" << ""  << -1   << "http://a.gg#ctx=a";
    QTest::newRow("id")      << "http://a.gg" << "a" << "b" << -1   << "http://a.gg#ctx=a&id=b";
    QTest::newRow("time")    << "http://a.gg" << ""  << ""  << 2000 << "http://a.gg#t=2";

    QTest::newRow("clear")    << "http://a.gg#ctx=a&id=b" << ""  << "" << -1 << "http://a.gg";
    QTest::newRow("clear id") << "http://a.gg#ctx=a&id=b" << "c" << "" << -1
                              << "http://a.gg#ctx=c";
}

void TestAbstractBackend::applyContext()
{
    QFETCH(QString, source);
    QFETCH(QString, context);
    QFETCH(QString, contextId);
    QFETCH(int, currentTime);

    QTEST(WAbstractBackend::applyContext(source, context, contextId, currentTime), "result");
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::load()
{
    QSignalSpy spy(_backend, SIGNAL(sourceChanged()));

    _backend->loadSource("a.mp4", 1000, 100);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->text(), QString("source:a.mp4"));

    QCOMPARE(_backend->source     (), QString("a.mp4"));
    QCOMPARE(_backend->duration   (), 1000);
    QCOMPARE(_backend->currentTime(), 100);

    QVERIFY(_backend->sourceIsVideo());

    QVERIFY(_backend->sourceIsAudio() == false);

    // NOTE: The same source only changes the time.
    _backend->loadSource("a.mp4", -1, 200);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->currentTime(), 200);

    _backend->play();

    _backend->loadSource("a.mp4", -1, 300);

    QCOMPARE(_backend->text(), QString("play seek:300"));

    // NOTE: These belong to the source.
    _backend->setVbml     (true);
    _backend->setLive     (true);
    _backend->setFrameRate(25.0);

    _backend->setSubtitles(QList<WSubtitle>() << WSubtitle("a"));

    _backend->applyTracks(QList<WBackendTrack>()
                          << WBackendTrack(1, WAbstractBackend::TrackVideo, "a")
                          << WBackendTrack(2, WAbstractBackend::TrackAudio, "b"));

    _backend->setSource("b.mp3");

    // NOTE: The backend keeps playing.
    QCOMPARE(_backend->text(), QString("source:b.mp3"));

    QVERIFY(_backend->isPlaying());

    QCOMPARE(_backend->duration   (), -1);
    QCOMPARE(_backend->currentTime(), -1);
    QCOMPARE(_backend->frameRate  (), 0.0);
    QCOMPARE(_backend->countVideos(), 0);
    QCOMPARE(_backend->countAudios(), 0);

    QVERIFY(_backend->isVbml() == false);
    QVERIFY(_backend->isLive() == false);

    QVERIFY(_backend->subtitles().isEmpty());

    QVERIFY(_backend->sourceIsAudio());

    // NOTE: The backend stops when it's paused.
    _backend->pause();

    _backend->setSource("c");

    QCOMPARE(_backend->text(), QString("pause stop source:c"));

    _backend->play ();
    _backend->clear();

    QCOMPARE(_backend->text(), QString("play stop source:"));

    QVERIFY(_backend->isStopped());

    QVERIFY(_backend->source().isEmpty());
}

void TestAbstractBackend::play()
{
    // NOTE: These do nothing without a source.
    _backend->play  ();
    _backend->replay();
    _backend->pause ();
    _backend->stop  ();

    QVERIFY(_backend->calls.isEmpty());

    _backend->setSource("a");

    _backend->text();

    QSignalSpy spy       (_backend, SIGNAL(stateChanged  ()));
    QSignalSpy spyStarted(_backend, SIGNAL(startedChanged()));

    _backend->pause();

    for (int i = 0; i < 2; i++) _backend->play();

    QVERIFY(_backend->isPlaying ());
    QVERIFY(_backend->hasStarted());

    _backend->setStateLoad(WAbstractBackend::StateLoadBuffering);

    QVERIFY(_backend->isLoading  ());
    QVERIFY(_backend->isBuffering());

    for (int i = 0; i < 2; i++) _backend->pause();

    QVERIFY(_backend->isPaused  ());
    QVERIFY(_backend->isDefault ());
    QVERIFY(_backend->hasStarted());

    _backend->setCurrentTime(100);

    _backend->play();

    QCOMPARE(_backend->currentTime(), 100);

    _backend->replay();

    QCOMPARE(_backend->currentTime(), -1);

    _backend->setCurrentTime(100);

    _backend->setStateLoad(WAbstractBackend::StateLoadStarting);

    QVERIFY(_backend->isStarting());

    _backend->setStateLoad(WAbstractBackend::StateLoadResuming);

    QVERIFY(_backend->isResuming());

    for (int i = 0; i < 2; i++) _backend->stop();

    QVERIFY(_backend->isStopped());
    QVERIFY(_backend->isDefault());

    QVERIFY(_backend->hasStarted() == false);

    QCOMPARE(_backend->currentTime(), -1);

    QCOMPARE(_backend->text(), QString("play pause play play stop"));

    QCOMPARE(spy       .count(), 4);
    QCOMPARE(spyStarted.count(), 2);
}

void TestAbstractBackend::refused()
{
    _backend->setSource("a");

    _backend->result = false;

    _backend->play  ();
    _backend->replay();

    QVERIFY(_backend->isStopped());

    _backend->setState(WAbstractBackend::StatePlaying);

    _backend->pause();
    _backend->stop ();

    QVERIFY(_backend->isPlaying());
}

void TestAbstractBackend::seek()
{
    _backend->loadSource("a", 1000);

    _backend->text();

    // NOTE: The backend seeks when it starts.
    _backend->seek(-10);

    QCOMPARE(_backend->currentTime(), 0);

    _backend->seek(5000);

    QCOMPARE(_backend->currentTime(), 5000);

    QVERIFY(_backend->calls.isEmpty());

    _backend->play();

    QSignalSpy spy(_backend, SIGNAL(currentTimeChanged()));

    for (int i = 0; i < 2; i++) _backend->seek(500);

    QCOMPARE(spy.count(), 1);

    _backend->seek(2000);

    QCOMPARE(_backend->currentTime(), 1000);

    _backend->seek(-1);

    QCOMPARE(_backend->text(), QString("play seek:500 seek:1000 seek:0"));
}

void TestAbstractBackend::end()
{
    _backend->loadSource("a", 1000);

    _backend->play();

    _backend->text();

    QSignalSpy spy       (_backend, SIGNAL(ended       ()));
    QSignalSpy spyChanged(_backend, SIGNAL(endedChanged()));

    _backend->setCurrentTime(1000);

    for (int i = 0; i < 2; i++) _backend->setEnded(true);

    QVERIFY(_backend->hasEnded());

    QCOMPARE(_backend->currentTime(), -1);

    QCOMPARE(spy.count(), 1);

    // NOTE: A new time clears it.
    _backend->setCurrentTime(1);

    QVERIFY(_backend->hasEnded() == false);

    QCOMPARE(spyChanged.count(), 2);

    QVERIFY(_backend->calls.isEmpty());

    _backend->setRepeat(true);
    _backend->setEnded (true);

    QCOMPARE(_backend->text(), QString("play"));

    QVERIFY(_backend->hasEnded() == false);

    QCOMPARE(_backend->currentTime(), -1);

    QCOMPARE(spy.count(), 1);
}

void TestAbstractBackend::error()
{
    _backend->setSource("a");

    _backend->play();

    QSignalSpy spy(_backend, SIGNAL(error(const QString &)));

    QTest::ignoreMessage(QtWarningMsg, "WAbstractBackend::stopError: message.");

    _backend->stopError("message");

    QCOMPARE(spy.count(), 1);

    QCOMPARE(spy.first().first().toString(), QString("message"));

    QVERIFY(_backend->isStopped());
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::settings()
{
    QSignalSpy spyRepeat(_backend, SIGNAL(repeatChanged    ()));
    QSignalSpy spyOutput(_backend, SIGNAL(outputChanged    ()));
    QSignalSpy spyMode  (_backend, SIGNAL(sourceModeChanged()));

    WBackendAdjust adjust;

    adjust.enable = true;

    for (int i = 0; i < 2; i++)
    {
        _backend->setSpeed (2.0);
        _backend->setVolume(0.5);
        _backend->setRepeat(true);

        _backend->setOutput    (WAbstractBackend::OutputAudio);
        _backend->setQuality   (WAbstractBackend::Quality144);
        _backend->setSourceMode(WAbstractBackend::SourceSafe);
        _backend->setFillMode  (WAbstractBackend::Stretch);

        _backend->setTrackVideo(1);
        _backend->setTrackAudio(2);

        _backend->setScanOutput(true);

        _backend->setAdjust  (adjust);
        _backend->setSubtitle("a");
        _backend->setSize    (QSizeF(10, 10));
    }

    // NOTE: Setting the same value does nothing.
    QCOMPARE(_backend->text(), QString("speed:2 volume:0.5 output:3 quality:1 mode:1 fillMode:0"
                                       " video:1 audio:2 scan:1 adjust:1 size:10"));

    QCOMPARE(spyRepeat.count(), 1);
    QCOMPARE(spyOutput.count(), 1);
    QCOMPARE(spyMode  .count(), 1);

    QCOMPARE(_backend->subtitle(), QString("a"));

    QCOMPARE(_backend->getSize(), QSizeF(10, 10));

    // NOTE: The audio output needs an audio source.
    QCOMPARE(_backend->getMode(), WAbstractBackend::SourceSafe);

    _backend->setSourceMode(WAbstractBackend::SourceDefault);

    QCOMPARE(_backend->getMode(), WAbstractBackend::SourceAudio);

    _backend->setOutput(WAbstractBackend::OutputMedia);

    QCOMPARE(_backend->getMode(), WAbstractBackend::SourceDefault);
}

void TestAbstractBackend::replies()
{
    QSignalSpy spyVbml    (_backend, SIGNAL(vbmlChanged         ()));
    QSignalSpy spyLive    (_backend, SIGNAL(liveChanged         ()));
    QSignalSpy spyDuration(_backend, SIGNAL(durationChanged     ()));
    QSignalSpy spyProgress(_backend, SIGNAL(progressChanged     ()));
    QSignalSpy spyRate    (_backend, SIGNAL(frameRateChanged    ()));
    QSignalSpy spyOutput  (_backend, SIGNAL(outputActiveChanged ()));
    QSignalSpy spyQuality (_backend, SIGNAL(qualityActiveChanged()));
    QSignalSpy spyChapters(_backend, SIGNAL(chaptersChanged     ()));
    QSignalSpy spyAmbient (_backend, SIGNAL(ambientChanged      ()));
    QSignalSpy spySubtitle(_backend, SIGNAL(subtitlesChanged    ()));

    QList<WChapter> chapters;

    chapters.append(WChapter(100));

    QList<WSubtitle> subtitles;

    subtitles.append(WSubtitle("a", "b"));

    for (int i = 0; i < 2; i++)
    {
        _backend->setVbml         (true);
        _backend->setLive         (true);
        _backend->setDuration     (100);
        _backend->setProgress     (0.5);
        _backend->setFrameRate    (25.0);
        _backend->setOutputActive (WAbstractBackend::OutputAudio);
        _backend->setQualityActive(WAbstractBackend::Quality720);
        _backend->setChapters     (chapters);
        _backend->setAmbient      ("a");
        _backend->setSubtitles    (subtitles);
    }

    QCOMPARE(spyVbml    .count(), 1);
    QCOMPARE(spyLive    .count(), 1);
    QCOMPARE(spyDuration.count(), 1);
    QCOMPARE(spyProgress.count(), 1);
    QCOMPARE(spyRate    .count(), 1);
    QCOMPARE(spyOutput  .count(), 1);
    QCOMPARE(spyQuality .count(), 1);
    QCOMPARE(spyChapters.count(), 1);
    QCOMPARE(spyAmbient .count(), 1);
    QCOMPARE(spySubtitle.count(), 1);

    QVERIFY(_backend->isVbml());
    QVERIFY(_backend->isLive());

    QCOMPARE(_backend->duration     (), 100);
    QCOMPARE(_backend->progress     (), 0.5);
    QCOMPARE(_backend->frameRate    (), 25.0);
    QCOMPARE(_backend->outputActive (), WAbstractBackend::OutputAudio);
    QCOMPARE(_backend->qualityActive(), WAbstractBackend::Quality720);
    QCOMPARE(_backend->ambient      (), QString("a"));

    QVERIFY(_backend->chapters () == chapters);
    QVERIFY(_backend->subtitles() == subtitles);
}

void TestAbstractBackend::context()
{
    _backend->loadSource("http://a.gg", -1, 2000);

    QSignalSpy spy      (_backend, SIGNAL(contextChanged()));
    QSignalSpy spySource(_backend, SIGNAL(sourceChanged ()));

    for (int i = 0; i < 2; i++) _backend->setContext("a", "b");

    QCOMPARE(spy      .count(), 1);
    QCOMPARE(spySource.count(), 1);

    QCOMPARE(_backend->context  (), QString("a"));
    QCOMPARE(_backend->contextId(), QString("b"));

    QCOMPARE(_backend->source(), QString("http://a.gg#ctx=a&id=b&t=2"));
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::applyTracks()
{
    QList<WBackendTrack> tracks;

    tracks.append(WBackendTrack(10, WAbstractBackend::TrackVideo, "a"));
    tracks.append(WBackendTrack(20, WAbstractBackend::TrackAudio, "b"));
    tracks.append(WBackendTrack(21, WAbstractBackend::TrackAudio, "c"));

    _backend->applyTracks(tracks, 10, 21);

    QCOMPARE(_backend->countVideos(), 1);
    QCOMPARE(_backend->countAudios(), 2);

    QCOMPARE(_backend->videos().count(), 1);
    QCOMPARE(_backend->audios().count(), 2);

    QCOMPARE(_backend->trackVideo(), 10);
    QCOMPARE(_backend->trackAudio(), 21);

    QVERIFY(_backend->calls.isEmpty());

    QCOMPARE(_backend->idVideo(0), 10);
    QCOMPARE(_backend->idAudio(1), 21);

    QCOMPARE(_backend->indexVideo(10), 0);
    QCOMPARE(_backend->indexAudio(21), 1);

    QCOMPARE(_backend->videoName(10), QString("a"));
    QCOMPARE(_backend->audioName(21), QString("c"));

    QCOMPARE(_backend->idVideo(-1), -1);
    QCOMPARE(_backend->idVideo( 1), -1);
    QCOMPARE(_backend->idAudio(-1), -1);
    QCOMPARE(_backend->idAudio( 2), -1);

    QCOMPARE(_backend->indexVideo(20), -1);
    QCOMPARE(_backend->indexAudio(10), -1);

    QVERIFY(_backend->videoName(20).isEmpty());
    QVERIFY(_backend->audioName(10).isEmpty());

    // NOTE: The tracks we already have are applied to the new ones.
    _backend->applyTracks(tracks, 1, 2);

    QCOMPARE(_backend->text(), QString("video:10 audio:21"));
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::outputs()
{
    OutputWatcher watcher;

    for (int i = 0; i < 2; i++) _backend->registerWatcher(&watcher);

    QSignalSpy spyAdd   (_backend, SIGNAL(outputAdded  (const WBackendOutput &)));
    QSignalSpy spyRemove(_backend, SIGNAL(outputRemoved(int)));

    const WBackendOutput * output
        = _backend->addOutput(WBackendOutput("a", "label", WAbstractBackend::OutputChromecast));

    // NOTE: The pointers have to stay valid.
    for (int i = 0; i < 20; i++) _backend->addOutput(WBackendOutput(QString::number(i)));

    QCOMPARE(_backend->countOutputs(), 22);

    QCOMPARE(spyAdd.count(), 21);

    QCOMPARE(watcher.calls.mid(0, 2), QStringList() << "+1:1" << "+");

    watcher.calls.clear();

    QCOMPARE(_backend->indexOutput(output), 1);

    QCOMPARE(_backend->outputPointerAt(1), output);

    QCOMPARE(output->label, QString("label"));

    QVERIFY(_backend->outputAt(1) == *output);

    QVERIFY(_backend->outputAt(-1) == WBackendOutput());
    QVERIFY(_backend->outputAt(22) == WBackendOutput());

    QVERIFY(_backend->outputPointerAt(-1) == NULL);
    QVERIFY(_backend->outputPointerAt(22) == NULL);

    QCOMPARE(_backend->indexOutput(NULL), -1);

    for (int i = 0; i < 2; i++) _backend->setCurrentOutput(1);

    QCOMPARE(_backend->text(), QString("current:a"));

    QCOMPARE(_backend->currentOutputPointer(), output);

    QCOMPARE(_backend->outputName(), QString("a"));
    QCOMPARE(_backend->outputType(), WAbstractBackend::OutputChromecast);

    QVERIFY(_backend->removeOutput(_backend->outputPointerAt(5)));

    QCOMPARE(_backend->currentOutput(), 1);

    // NOTE: The current output moves with the list.
    QVERIFY(_backend->removeOutput(_backend->outputPointerAt(0)));

    QCOMPARE(_backend->currentOutput(), 0);

    QCOMPARE(_backend->currentOutputPointer(), output);

    QCOMPARE(spyRemove.count(), 2);

    QVERIFY(_backend->removeOutput(NULL) == false);

    QCOMPARE(watcher.calls, QStringList() << "1" << "-5:5" << "-" << "-0:0" << "-" << "0");

    for (int i = 0; i < 2; i++) _backend->unregisterWatcher(&watcher);

    _backend->setCurrentOutput(1);

    QCOMPARE(watcher.calls.count(), 6);
}

void TestAbstractBackend::outputRestore()
{
    WBackendOutput output("a", WAbstractBackend::OutputChromecast);

    _backend->addOutput(output);

    _backend->setCurrentOutput(1);

    _backend->removeOutput(_backend->outputPointerAt(1));

    QCOMPARE(_backend->currentOutput(), -1);

    QVERIFY(_backend->currentOutputPointer() == NULL);

    // NOTE: We keep the name to select it again.
    QCOMPARE(_backend->outputName(), QString("a"));

    _backend->addOutput(WBackendOutput("b", WAbstractBackend::OutputChromecast));

    QCOMPARE(_backend->currentOutput(), -1);

    _backend->addOutput(output);

    QCOMPARE(_backend->currentOutput(), 2);

    _backend->setCurrentOutput(10);

    QCOMPARE(_backend->currentOutput(), 10);

    QVERIFY(_backend->outputName().isEmpty());
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::filter()
{
    BackendFilter filter;

    QSignalSpy spy(_backend, SIGNAL(filterChanged()));

    for (int i = 0; i < 2; i++) _backend->setFilter(&filter);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->filter(), &filter);

    _backend->addOutput(WBackendOutput("a"));

    QCOMPARE(_backend->outputAt(1).label, QString("filter"));

    // NOTE: The time is only filtered once.
    _backend->loadSource("http://a.gg", 100, 10);

    QCOMPARE(_backend->duration   (), 100);
    QCOMPARE(_backend->currentTime(), 11);

    _backend->setVolume(0.8);

    QCOMPARE(_backend->volume(), 0.5);

    _backend->setContext("a", "b");

    QCOMPARE(_backend->context  (), QString("filter"));
    QCOMPARE(_backend->contextId(), QString("b"));

    _backend->setSubtitles(QList<WSubtitle>() << WSubtitle("a"));

    QVERIFY(_backend->subtitles().isEmpty());

    _backend->setChapters(QList<WChapter>() << WChapter(1));

    // FIXME: The filtered values are not used, no application filters them.
    QEXPECT_FAIL("", "Filter chapters", Continue);

    QVERIFY(_backend->chapters().isEmpty());

    _backend->setAmbient("a");

    QEXPECT_FAIL("", "Filter ambient", Continue);

    QCOMPARE(_backend->ambient(), QString("filter"));

    // NOTE: The default filter changes nothing.
    WBackendFilter filterDefault;

    _backend->setFilter(&filterDefault);

    QCOMPARE(_backend->addOutput(WBackendOutput("b"))->name, QString("b"));

    QVERIFY(_backend->removeOutput(_backend->outputPointerAt(2)));

    _backend->play();

    _backend->setStateLoad    (WAbstractBackend::StateLoadBuffering);
    _backend->setVbml         (true);
    _backend->setLive         (true);
    _backend->setCurrentTime  (20);
    _backend->setDuration     (200);
    _backend->setProgress     (0.5);
    _backend->setOutput       (WAbstractBackend::OutputAudio);
    _backend->setOutputActive (WAbstractBackend::OutputAudio);
    _backend->setQuality      (WAbstractBackend::Quality720);
    _backend->setQualityActive(WAbstractBackend::Quality720);
    _backend->setSourceMode   (WAbstractBackend::SourceSafe);
    _backend->setSpeed        (2.0);
    _backend->setVolume       (0.8);
    _backend->setFillMode     (WAbstractBackend::Stretch);
    _backend->setScanOutput   (true);
    _backend->setCurrentOutput(1);
    _backend->setContext      ("a", "c");

    WBackendAdjust adjust;

    adjust.enable = true;

    _backend->setAdjust(adjust);

    _backend->setChapters (QList<WChapter> () << WChapter(2));
    _backend->setAmbient  ("b");
    _backend->setSubtitles(QList<WSubtitle>() << WSubtitle("b"));

    QVERIFY(_backend->isPlaying  ());
    QVERIFY(_backend->isBuffering());
    QVERIFY(_backend->isVbml     ());
    QVERIFY(_backend->isLive     ());
    QVERIFY(_backend->scanOutput ());

    QVERIFY(_backend->adjust() == adjust);

    QCOMPARE(_backend->currentTime      (), 20);
    QCOMPARE(_backend->duration         (), 200);
    QCOMPARE(_backend->currentOutput    (), 1);
    QCOMPARE(_backend->progress         (), 0.5);
    QCOMPARE(_backend->speed            (), 2.0);
    QCOMPARE(_backend->volume           (), 0.8);
    QCOMPARE(_backend->output           (), WAbstractBackend::OutputAudio);
    QCOMPARE(_backend->outputActive     (), WAbstractBackend::OutputAudio);
    QCOMPARE(_backend->quality          (), WAbstractBackend::Quality720);
    QCOMPARE(_backend->qualityActive    (), WAbstractBackend::Quality720);
    QCOMPARE(_backend->sourceMode       (), WAbstractBackend::SourceSafe);
    QCOMPARE(_backend->fillMode         (), WAbstractBackend::Stretch);
    QCOMPARE(_backend->context          (), QString("a"));
    QCOMPARE(_backend->ambient          (), QString("b"));
    QCOMPARE(_backend->chapters ().count(), 1);
    QCOMPARE(_backend->subtitles().count(), 1);

    _backend->setEnded(true);

    QVERIFY(_backend->hasEnded());
}

void TestAbstractBackend::frame()
{
    _backend->image = QImage(4, 2, QImage::Format_RGB32);

    WBackendFrame frame;

    _backend->synchronize(&frame);

    _backend->drawFrame  (NULL, QRect());
    _backend->updateFrame();
    _backend->nextFrame  ();

    QCOMPARE(_backend->text(), QString("synchronize draw update next"));

    QCOMPARE(_backend->getFrame    ().width(), 4);
    QCOMPARE(_backend->getFrameGray().width(), 4);

    QCOMPARE(_backend->getRect(), QRectF(0, 0, 4, 2));

    QVERIFY(_backend->createNode() == NULL);

    // NOTE: This does nothing without a player.
    _backend->applyFrame();
}

//-------------------------------------------------------------------------------------------------

void TestAbstractBackend::deleteBackend()
{
    QPointer<TestPlayerBackend> backend = new TestPlayerBackend;

    QVERIFY(backend->deleteBackend());

    QVERIFY(backend.isNull());
}

void TestAbstractBackend::deleteLater()
{
    QPointer<TestPlayerBackend> backend = new TestPlayerBackend;

    backend->setParent(_backend);

    backend->setSource("a");

    backend->play();

    // NOTE: This does nothing until we delete the backend.
    backend->deleteNow();

    QVERIFY(backend);

    backend->result = false;

    for (int i = 0; i < 2; i++) QVERIFY(backend->deleteBackend() == false);

    QVERIFY(backend->isStopped());

    QVERIFY(backend->parent() == NULL);

    backend->deleteNow();

    QVERIFY(backend.isNull());
}

W_TEST(TestAbstractBackend)

#include "TestAbstractBackend.moc"
