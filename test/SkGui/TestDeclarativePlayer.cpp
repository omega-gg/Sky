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
#include <WBroadcastServer>
#include <WControllerPlaylist>
#include <WDeclarativeAmbient>
#include <WDeclarativePlayer>
#include <WPlayer>
#include <WTabsTrack>

// Test includes
#include <Test.h>
#include "TestItem.h"
#include "TestPlayerBackend.h"

//-------------------------------------------------------------------------------------------------
// BackendFrame
//-------------------------------------------------------------------------------------------------

// NOTE: This backend gives a frame to the player.
class BackendFrame : public TestPlayerBackend
{
public: // Interface
    void setFrame(FrameState state, const QColor & color = QColor())
    {
        this->state = state;

        if (color.isValid())
        {
            image = QImage(8, 8, QImage::Format_RGB32);

            image.fill(color);
        }

        applyFrame();
    }

protected: // WAbstractBackend reimplementation
    /* virtual */ void backendSynchronize(WBackendFrame * frame)
    {
        frame->state = state;

#ifndef SK_NO_BACKENDFFMPEG
        swapTime   = frame->swapTime;
        swapPeriod = frame->swapPeriod;
#endif
    }

public: // Variables
    FrameState state;

    qint64 swapTime;
    qint64 swapPeriod;
};

//-------------------------------------------------------------------------------------------------
// HookNone
//-------------------------------------------------------------------------------------------------

// NOTE: This hook plays nothing.
class HookNone : public WAbstractHook
{
public:
    HookNone(WAbstractBackend * backend) : WAbstractHook(backend) {}

protected: // WAbstractHook implementation
    /* virtual */ bool hookCheck(const QString &) { return false; }
};

//-------------------------------------------------------------------------------------------------
// TestDeclarativePlayer
//-------------------------------------------------------------------------------------------------

class TestDeclarativePlayer : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void settings  ();
    void properties();
    void signals_  ();

    void interface();
    void tracks   ();

    void frame   ();
    void geometry();
    void swap    ();

    void ambient        ();
    void ambientOutput  ();
    void ambientSource  ();

private: // Functions
    void compare();

private: // Variables
    TestItem * _view;

    WDeclarativePlayer * _item;

    BackendFrame * _backend;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

// NOTE: The item has the same properties than its player.
void TestDeclarativePlayer::compare()
{
    const QMetaObject & meta = WDeclarativePlayer::staticMetaObject;

    int count = 0;

    for (int i = meta.propertyOffset(); i < meta.propertyCount(); i++)
    {
        QMetaProperty property = meta.property(i);

        QVariant value = _item->player()->property(property.name());

        if (value.isValid() == false) continue;

        // NOTE: The enums don't have the same type.
        if (property.isEnumType())
        {
            QVERIFY2(property.read(_item).toInt() == value.toInt(), property.name());
        }
        else if (value.canConvert<QString>())
        {
            QVERIFY2(property.read(_item).toString() == value.toString(), property.name());
        }
        else continue;

        count++;
    }

    QVERIFY(count > 50);
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestDeclarativePlayer::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestDeclarativePlayer::init()
{
    _view = new TestItem;

    _item = new WDeclarativePlayer;

    _view->add(_item);

    _backend = new BackendFrame;
}

void TestDeclarativePlayer::cleanup()
{
    // NOTE: The player deletes its backend.
    if (_item->backend() == NULL) delete _backend;

    delete _item;
    delete _view;
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativePlayer::create()
{
    QVERIFY(_item->player());

    QVERIFY(_item->backend () == NULL);
    QVERIFY(_item->server  () == NULL);
    QVERIFY(_item->playlist() == NULL);
    QVERIFY(_item->tabs    () == NULL);
    QVERIFY(_item->tab     () == NULL);

    QVERIFY(_item->hooks    ().isEmpty());
    QVERIFY(_item->chapters ().isEmpty());
    QVERIFY(_item->subtitles().isEmpty());

    QVERIFY(_item->trackDate().isValid() == false);

    QVERIFY(_item->getFrame    ().isNull());
    QVERIFY(_item->getFrameGray().isNull());
    QVERIFY(_item->getRect     ().isNull());
    QVERIFY(_item->getGeometry ().isNull());

    compare();

    _item->setBackend(NULL);

    QVERIFY(_item->backend() == NULL);

    _item->setBackend(_backend);

    QVERIFY(_item->backend() == _backend);

    QVERIFY(_backend->text().endsWith("size:16"));
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativePlayer::settings()
{
    _item->setSource       ("a");
    _item->setSpeed        (2.0);
    _item->setVolume       (0.5);
    _item->setAutoPlay     (true);
    _item->setShuffle      (true);
    _item->setRepeat       (WDeclarativePlayer::RepeatOne);
    _item->setOutput       (WAbstractBackend::OutputAudio);
    _item->setQuality      (WAbstractBackend::Quality720);
    _item->setSourceMode   (WAbstractBackend::SourceSafe);
    _item->setFillMode     (WAbstractBackend::Stretch);
    _item->setTrackVideo   (1);
    _item->setTrackAudio   (2);
    _item->setScanOutput   (true);
    _item->setCurrentOutput(3);
    _item->setSubtitle     ("b");
    _item->setPauseTimeout (1000);
    _item->setVideoTag     (true);

    _item->applyAdjust(true, 1, 2, 3, 4, 5);

    QCOMPARE(_item->source       (), QString("a"));
    QCOMPARE(_item->speed        (), 2.0);
    QCOMPARE(_item->volume       (), 0.5);
    QCOMPARE(_item->repeat       (), WDeclarativePlayer::RepeatOne);
    QCOMPARE(_item->output       (), WAbstractBackend::OutputAudio);
    QCOMPARE(_item->quality      (), WAbstractBackend::Quality720);
    QCOMPARE(_item->sourceMode   (), WAbstractBackend::SourceSafe);
    QCOMPARE(_item->fillMode     (), WAbstractBackend::Stretch);
    QCOMPARE(_item->trackVideo   (), 1);
    QCOMPARE(_item->trackAudio   (), 2);
    QCOMPARE(_item->currentOutput(), 3);
    QCOMPARE(_item->subtitle     (), QString("b"));
    QCOMPARE(_item->pauseTimeout (), 1000);

    QVERIFY(_item->autoPlay  ());
    QVERIFY(_item->shuffle   ());
    QVERIFY(_item->scanOutput());
    QVERIFY(_item->videoTag  ());

    WBackendAdjust adjust = _item->adjust();

    QVERIFY(adjust.enable);

    QCOMPARE(adjust.contrast,   1.0f);
    QCOMPARE(adjust.brightness, 2.0f);
    QCOMPARE(adjust.hue,        3.0f);
    QCOMPARE(adjust.saturation, 4.0f);
    QCOMPARE(adjust.gamma,      5.0f);

    compare();

    WBroadcastServer server(0);

    _item->setServer(&server);

    QVERIFY(_item->server() == &server);

    _item->setServer(NULL);

    _item->setBackend(_backend);

    QList<WAbstractHook *> hooks;

    HookNone hook(_backend);

    hooks.append(&hook);

    _item->setHooks(hooks);

    QCOMPARE(_item->hooks(), hooks);
}

void TestDeclarativePlayer::properties()
{
    WPlaylist playlist;

    playlist.addSources("a\nb\nc");

    _item->setBackend (_backend);
    _item->setPlaylist(&playlist);

    playlist.setCurrentIndex(1);

    _item->play();

    QVERIFY(_item->isPlaying());

    _backend->addOutput(WBackendOutput("output", WAbstractBackend::OutputChromecast));

    _backend->setStateLoad    (WAbstractBackend::StateLoadBuffering);
    _backend->setVbml         (true);
    _backend->setLive         (true);
    _backend->setStarted      (true);
    _backend->setDuration     (3000);
    _backend->setCurrentTime  (1000);
    _backend->setProgress     (0.5);
    _backend->setFrameRate    (30);
    _backend->setOutputActive (WAbstractBackend::OutputMedia);
    _backend->setQualityActive(WAbstractBackend::Quality720);
    _backend->setContext      ("context", "id");
    _backend->setAmbient      ("ambient");

    _item->setCurrentOutput(1);

    QVERIFY(_item->isPlaying  ());
    QVERIFY(_item->isLoading  ());
    QVERIFY(_item->isBuffering());
    QVERIFY(_item->isVbml     ());
    QVERIFY(_item->isLive     ());
    QVERIFY(_item->hasStarted ());

    QCOMPARE(_item->duration    (), 3000);
    QCOMPARE(_item->currentTime (), 1000);
    QCOMPARE(_item->progress    (), 0.5);
    QCOMPARE(_item->frameRate   (), 30.0);
    QCOMPARE(_item->context     (), QString("context"));
    QCOMPARE(_item->contextId   (), QString("id"));
    QCOMPARE(_item->ambient     (), QString("ambient"));
    QCOMPARE(_item->outputName  (), QString("output"));
    QCOMPARE(_item->countOutputs(), 2);
    QCOMPARE(_item->count       (), 3);
    QCOMPARE(_item->trackIndex  (), 1);

    QVERIFY(_item->playlist() == &playlist);

    QVERIFY(_item->hasPreviousTrack());
    QVERIFY(_item->hasNextTrack    ());

    compare();

    _item->setPlaylist(NULL);
}

void TestDeclarativePlayer::signals_()
{
    const QMetaObject & meta = WDeclarativePlayer::staticMetaObject;

    // NOTE: The item sends the signals of its player.
    for (int i = meta.methodOffset(); i < meta.methodCount(); i++)
    {
        QMetaMethod method = meta.method(i);

        if (method.methodType() != QMetaMethod::Signal) continue;

        QByteArray name = method.name();

        // NOTE: This one comes from the item.
        if (name == "frameUpdated") continue;

        QSignalSpy spy(_item, method);

        QVERIFY2(QMetaObject::invokeMethod(_item->player(), name.constData()), name.constData());

        QVERIFY2(spy.count() == 1, name.constData());
    }
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativePlayer::interface()
{
    _item->setBackend(_backend);

    _item->setSource("a");

    _backend->setDuration(1000);

    _backend->text();

    _item->play();
    _item->seek(10);
    _item->nextFrame();
    _item->pause();

    QVERIFY(_item->isPaused());

    _item->togglePlay();

    QVERIFY(_item->isPlaying());

    _item->replay();
    _item->stop  ();

    QVERIFY(_item->isStopped());

    QString text = _backend->text();

    QVERIFY(text.startsWith("play seek:10 next pause play"));
    QVERIFY(text.endsWith  ("stop"));

    QCOMPARE(_item->toVbml("a", 1000), _item->player()->toVbml("a", 1000));

    _item->clear();

    QCOMPARE(_item->source(), QString());

    WPlaylist playlist;

    playlist.addSources("a\nb\nc");

    playlist.setCurrentIndex(0);

    _item->setPlaylist(&playlist);

    _item->setNextTrack();

    QCOMPARE(_item->trackIndex(), 1);

    _item->setPreviousTrack();

    QCOMPARE(_item->trackIndex(), 0);

    _item->setPlaylist(NULL);

    WTabsTrack tabs;

    _item->setTabs(&tabs);

    QVERIFY(_item->tabs() == &tabs);

    _item->reloadSource        ();
    _item->updateHighlightedTab();

    _item->setTabs(NULL);
}

void TestDeclarativePlayer::tracks()
{
    _item->setBackend(_backend);

    QList<WBackendTrack> tracks;

    tracks.append(WBackendTrack(3, WAbstractBackend::TrackVideo, "video"));
    tracks.append(WBackendTrack(5, WAbstractBackend::TrackAudio, "audio"));

    _backend->applyTracks(tracks, 3, 5);

    QCOMPARE(_item->countVideos(), 1);
    QCOMPARE(_item->countAudios(), 1);

    QCOMPARE(_item->idVideo   (0), 3);
    QCOMPARE(_item->idAudio   (0), 5);
    QCOMPARE(_item->indexVideo(3), 0);
    QCOMPARE(_item->indexAudio(5), 0);
    QCOMPARE(_item->videoName (3), QString("video"));
    QCOMPARE(_item->audioName (5), QString("audio"));

    QCOMPARE(_item->chaptersData (), _item->player()->chaptersData ());
    QCOMPARE(_item->subtitlesData(), _item->player()->subtitlesData());
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativePlayer::frame()
{
    _item->setBackend(_backend);

    QSignalSpy spy(_item, SIGNAL(frameUpdated()));

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::white));

    _backend->setFrame(WAbstractBackend::FrameReset, Qt::red);

    QCOMPARE(spy.count(), 1);

    QImage shot = _view->grabWindow();

    QCOMPARE(shot.pixelColor( 4,  4), QColor(Qt::red));
    QCOMPARE(shot.pixelColor(12, 12), QColor(Qt::white));

    QCOMPARE(_item->getFrame    ().size(), QSize(8, 8));
    QCOMPARE(_item->getFrameGray().size(), QSize(8, 8));

    _backend->setFrame(WAbstractBackend::FrameUpdate, Qt::blue);

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::blue));

    // NOTE: The frame stays there until the next one.
    _item->setFillMode(WAbstractBackend::Stretch);

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::blue));

    _backend->setFrame(WAbstractBackend::FrameClear);

    QCOMPARE(_view->pixel(4, 4), QColor(Qt::white));
}

void TestDeclarativePlayer::geometry()
{
    _item->setBackend(_backend);

    _backend->image = QImage(8, 4, QImage::Format_RGB32);

    QCOMPARE(_item->getRect(), QRectF(0, 0, 8, 4));

    WAbstractBackend::FillMode modes[] = { WAbstractBackend::Stretch,
                                           WAbstractBackend::PreserveAspectFit,
                                           WAbstractBackend::PreserveAspectCrop };

    for (int i = 0; i < 3; i++)
    {
        _item->setFillMode(modes[i]);

        QCOMPARE(_item->getGeometry(), QRectF(4, 6, 8, 4));
    }

    _backend->text();

    _item->setSize(QSizeF(32, 16));

    QCOMPARE(_backend->text(), QString("size:32"));

    _item->setPosition(QPointF(1, 1));

    QCOMPARE(_backend->text(), QString());
}

void TestDeclarativePlayer::swap()
{
#ifdef SK_NO_BACKENDFFMPEG
    QSKIP("This is for the FFmpeg backend");
#else
    _item->setBackend(_backend);

    _backend->setFrame(WAbstractBackend::FrameUpdate, Qt::red);

    // NOTE: The window has not been rendered yet.
    QCOMPARE(_backend->swapTime, 0);

    QVERIFY(_backend->swapPeriod > 0);

    emit _view->frameSwapped();

    _backend->setFrame(WAbstractBackend::FrameUpdate, Qt::red);

    qint64 time = _backend->swapTime;

    QVERIFY(time > 0);

    // NOTE: The second frame is late, so the player updates the window.
    QTest::qSleep(30);

    emit _view->frameSwapped();

    _backend->setFrame(WAbstractBackend::FrameUpdate, Qt::red);

    QVERIFY(_backend->swapTime > time);

    // NOTE: The times are cleared when the window changes.
    _item->setParentItem(NULL);

    _view->add(_item);

    _backend->setFrame(WAbstractBackend::FrameUpdate, Qt::red);

    QCOMPARE(_backend->swapTime, 0);
#endif
}

//-------------------------------------------------------------------------------------------------

void TestDeclarativePlayer::ambient()
{
    TestPlayerBackend * backend = new TestPlayerBackend;

    WDeclarativeAmbient ambient;

    ambient.setBackend(backend);

    QCOMPARE(ambient.repeat(), WDeclarativePlayer::RepeatOne);
    QCOMPARE(ambient.output(), WAbstractBackend::OutputAudio);

    _item->setBackend(_backend);

    _item->setVolume(0.5);

    QSignalSpy spy(&ambient, SIGNAL(playerSourceChanged()));

    for (int i = 0; i < 2; i++)
    {
        ambient.setPlayerSource(_item);
    }

    QCOMPARE(spy.count(), 1);

    QVERIFY(ambient.playerSource() == _item);

    QCOMPARE(ambient.volume(), 0.5);

    // NOTE: Nothing happens without an ambient.
    _item->setSource("a");
    _item->play();

    QCOMPARE(ambient.source(), QString());

    _backend->setAmbient("ambient");

    QCOMPARE(ambient.source(), QString("ambient"));

    QVERIFY(ambient.isPlaying());

    _item->setVolume(0.8);

    QCOMPARE(ambient.volume(), 0.8);

    _item->pause();

    QVERIFY(ambient.isPaused());

    _item->play();

    QVERIFY(ambient.isPlaying());

    _item->stop();

    QVERIFY(ambient.isPlaying() == false);

    ambient.setPlayerSource(NULL);

    QCOMPARE(ambient.source(), QString());

    _item->setVolume(0.2);

    QCOMPARE(ambient.volume(), 0.8);
}

void TestDeclarativePlayer::ambientOutput()
{
    TestPlayerBackend * backend = new TestPlayerBackend;

    WDeclarativeAmbient ambient;

    ambient.setBackend(backend);

    _item->setBackend(_backend);

    ambient.setPlayerSource(_item);

    _item->setSource("a");

    _backend->addOutput(WBackendOutput("output", WAbstractBackend::OutputChromecast));

    _backend->setAmbient("ambient");

    QCOMPARE(ambient.source(), QString("ambient"));

    backend->setCurrentTime(1000);

    // NOTE: An output plays the ambient itself.
    _item->setCurrentOutput(1);

    QVERIFY(_item->hasOutput());

    QCOMPARE(ambient.source(), QString());

    // NOTE: The ambient resumes at the same time.
    _item->setCurrentOutput(0);

    QCOMPARE(ambient.source(), QString("ambient"));

    QCOMPARE(ambient.currentTime(), 1000);
}

void TestDeclarativePlayer::ambientSource()
{
    TestPlayerBackend * backend = new TestPlayerBackend;

    WDeclarativeAmbient ambient;

    ambient.setBackend(backend);

    _item->setBackend(_backend);

    ambient.setPlayerSource(_item);

    _item->setSource("a");

    _backend->setAmbient("ambient");

    backend->setCurrentTime(1000);

    _backend->setAmbient("");

    QCOMPARE(ambient.source(), QString());

    _backend->setAmbient("ambient");

    QCOMPARE(ambient.currentTime(), 1000);

    // NOTE: Another source starts from the beginning.
    _item->setSource("b");

    QCOMPARE(ambient.source(), QString());

    _backend->setAmbient("");
    _backend->setAmbient("ambient");

    QCOMPARE(ambient.source(), QString("ambient"));

    QVERIFY(ambient.currentTime() != 1000);
}

W_TEST(TestDeclarativePlayer)

#include "TestDeclarativePlayer.moc"
