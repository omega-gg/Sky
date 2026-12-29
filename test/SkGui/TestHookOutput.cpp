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
#include <QTcpSocket>

// Sk includes
#include <WBroadcastClient>
#include <WControllerPlaylist>
#include <WHookOutput>

// Test includes
#include <Test.h>
#include "TestPlayerBackend.h"

//-------------------------------------------------------------------------------------------------
// TestHookOutput
//-------------------------------------------------------------------------------------------------

class TestHookOutput : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void create();

    void connectToHost   ();
    void connectOutput   ();
    void connectAnother  ();
    void connectionLost  ();
    void disconnectOutput();

    void playback();
    void settings();
    void options ();

    void replies  ();
    void tracks   ();
    void chapters ();
    void subtitles();
    void screen   ();

private: // Functions
    void connectHook(const QString & name = "name");

    // NOTE: This compares the messages that we got since the last time.
    bool waitMessages(const QString & text);

    void reply(WBroadcastReply::Type type, const QStringList & parameters = QStringList());

private: // Variables
    QTcpServer * _server;
    QTcpSocket * _socket;

    TestPlayerBackend * _backend;

    WHookOutput * _hook;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

void TestHookOutput::connectHook(const QString & name)
{
    _hook->connectToHost("connect/127.0.0.1:" + QString::number(_server->serverPort()) + '/'
                         + name + "/label");

    QTRY_VERIFY(_hook->isConnected() && _server->hasPendingConnections());

    _socket = _server->nextPendingConnection();

    // NOTE: The host gets the settings of the backend.
    QVERIFY(waitMessages("OUTPUT:media QUALITY:default FILLMODE:fit SPEED:1 VIDEO:-1 AUDIO:-1"
                         " ADJUST:0,1,1,0,1,1 SUBTITLE:"));
}

bool TestHookOutput::waitMessages(const QString & text)
{
    QByteArray data;

    QString result;

    bool ok = QTest::qWaitFor([&]()
    {
        data.append(_socket->readAll());

        while (data.length() > 3 && data.length() >= WBroadcastClient::getInt(data) + 4)
        {
            int length = WBroadcastClient::getInt(data);

            WBroadcastMessage message(data.mid(4, length));

            data.remove(0, length + 4);

            if (result.isEmpty() == false) result.append(' ');

            result.append(WBroadcastMessage::typeToString(message.type));

            if (message.parameters.count()) result.append(':' + message.parameters.join(','));
        }

        return (result.length() >= text.length());
    });

    if (ok && result == text) return true;

    qWarning("Messages: %s", result.toUtf8().constData());

    return false;
}

void TestHookOutput::reply(WBroadcastReply::Type type, const QStringList & parameters)
{
    _socket->write(WBroadcastReply(type, parameters).generateData());

    _socket->flush();
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestHookOutput::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }
}

void TestHookOutput::init()
{
    _server = new QTcpServer;

    _server->listen(QHostAddress::LocalHost);

    _socket = NULL;

    _backend = new TestPlayerBackend;

    _hook = new WHookOutput(_backend);
}

void TestHookOutput::cleanup()
{
    delete _backend;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

void TestHookOutput::create()
{
    QCOMPARE(_hook->countSettings(), 0);
    QCOMPARE(_hook->screenCount  (), 1);
    QCOMPARE(_hook->screen       (), 0);
    QCOMPARE(_hook->volume       (), 1.0);

    QVERIFY(_hook->isConnected() == false);
    QVERIFY(_hook->fullScreen () == false);
    QVERIFY(_hook->videoTag   () == false);
    QVERIFY(_hook->startup    () == false);

    QVERIFY(_hook->hasSetting("VOLUME") == false);

    QVERIFY(_hook->check("a") == false);

    _hook->connectToHost("invalid");

    QVERIFY(_hook->isConnected() == false);
}

//-------------------------------------------------------------------------------------------------

void TestHookOutput::connectToHost()
{
    QSignalSpy spy(_hook, SIGNAL(hookUpdated()));

    connectHook();

    if (QTest::currentTestFailed()) return;

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_backend->countOutputs (), 2);
    QCOMPARE(_backend->currentOutput(), 1);

    QCOMPARE(_backend->outputType(), WAbstractBackend::OutputVbml);

    QCOMPARE(_backend->outputAt(1).name,  QString("name"));
    QCOMPARE(_backend->outputAt(1).label, QString("label"));

    QVERIFY(_hook->check("a"));

    // NOTE: This is not a lost connection.
    _hook->disconnectHost();

    QCOMPARE(spy.count(), 2);

    QVERIFY(_hook->isConnected() == false);

    QVERIFY(_hook->check("a") == false);

    QTRY_COMPARE(_socket->state(), QAbstractSocket::UnconnectedState);

    // NOTE: The same host doesn't add another output.
    connectHook();

    if (QTest::currentTestFailed()) return;

    QCOMPARE(_backend->countOutputs(), 2);
}

void TestHookOutput::connectOutput()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    // NOTE: Selecting another output disconnects the host.
    _backend->setCurrentOutput(0);

    QVERIFY(_hook->isConnected() == false);

    _backend->addOutput(WBackendOutput("other"));

    _backend->setCurrentOutput(2);

    QVERIFY(_hook->isConnected() == false);

    // NOTE: Selecting the output connects to its host.
    _backend->setCurrentOutput(1);

    QTRY_VERIFY(_hook->isConnected());

    QVERIFY(_hook->check("a"));

    QCOMPARE(_backend->countOutputs (), 3);
    QCOMPARE(_backend->currentOutput(), 1);
}

void TestHookOutput::connectAnother()
{
    connectHook("a");

    if (QTest::currentTestFailed()) return;

    connectHook("b");

    if (QTest::currentTestFailed()) return;

    QCOMPARE(_backend->countOutputs (), 3);
    QCOMPARE(_backend->currentOutput(), 2);

    QCOMPARE(_backend->outputName(), QString("b"));

    QVERIFY(_hook->check("a"));
}

void TestHookOutput::connectionLost()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::VOLUME, QStringList() << "0.5");

    QTRY_COMPARE(_hook->countSettings(), 1);

    _hook->loadSource("a");

    reply(WBroadcastReply::STATE, QStringList() << "playing");

    QTRY_VERIFY(_backend->isPlaying());

    QTest::ignoreMessage(QtWarningMsg,
                         "WHookOutputPrivate::onConnectedChanged: Connection lost.");

    _socket->disconnectFromHost();

    QTRY_VERIFY(_hook->isConnected() == false);

    QVERIFY(_backend->isStopped());

    QCOMPARE(_backend->currentOutput(), 0);

    QCOMPARE(_hook->countSettings(), 0);

    QCOMPARE(_hook->volume(), 1.0);
}

void TestHookOutput::disconnectOutput()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::SCREEN,     QStringList() << "1" << "2");
    reply(WBroadcastReply::FULLSCREEN, QStringList() << "1");
    reply(WBroadcastReply::VIDEOTAG,   QStringList() << "1");
    reply(WBroadcastReply::STARTUP,    QStringList() << "1");
    reply(WBroadcastReply::CLEAR);
    reply(WBroadcastReply::SHUTDOWN);

    QTRY_COMPARE(_hook->countSettings(), 6);

    _hook->disconnectHost();

    QCOMPARE(_hook->countSettings(), 0);
    QCOMPARE(_hook->screenCount  (), 1);
    QCOMPARE(_hook->screen       (), 0);

    QVERIFY(_hook->fullScreen() == false);
    QVERIFY(_hook->videoTag  () == false);
    QVERIFY(_hook->startup   () == false);

    // NOTE: The backend settings are not sent anymore.
    _backend->setSpeed(2.0);

    QTest::ignoreMessage(QtWarningMsg, "WBroadcastClient::sendMessage: Not connected.");

    _hook->play();
}

//-------------------------------------------------------------------------------------------------

void TestHookOutput::playback()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    _backend->text();

    QSignalSpy spy(_hook, SIGNAL(sourceChanged()));

    for (int i = 0; i < 2; i++) _hook->loadSource("a.mp4", 1000, 100);

    QCOMPARE(spy.count(), 1);

    QCOMPARE(_hook->source(), QString("a.mp4"));

    QVERIFY(_hook->sourceIsVideo());

    QCOMPARE(_backend->duration   (), 1000);
    QCOMPARE(_backend->currentTime(), 100);

    _hook->play  ();
    _hook->replay();
    _hook->pause ();
    _hook->stop  ();
    _hook->seek  (10);

    QVERIFY(waitMessages("SOURCE:a.mp4,1000,100 SOURCE:a.mp4,1000,100 PLAY REPLAY PAUSE STOP"
                         " SEEK:10"));

    _hook->clearCache();
    _hook->shutdown  ();

    QVERIFY(waitMessages("CLEAR SHUTDOWN"));

    _backend->setState   (WAbstractBackend::StatePlaying);
    _backend->setProgress(0.5);

    for (int i = 0; i < 2; i++)
    {
        _hook->clear();

        QVERIFY(_hook->source().isEmpty());

        QVERIFY(_backend->isStopped());

        QCOMPARE(_backend->duration   (), -1);
        QCOMPARE(_backend->currentTime(), -1);
        QCOMPARE(_backend->progress   (), 0.0);
    }

    QCOMPARE(spy.count(), 2);

    // NOTE: The backend plays nothing on this computer.
    QVERIFY(_backend->calls.isEmpty());
}

void TestHookOutput::settings()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    _backend->setOutput    (WAbstractBackend::OutputAudio);
    _backend->setQuality   (WAbstractBackend::Quality720);
    _backend->setSourceMode(WAbstractBackend::SourceSafe);
    _backend->setFillMode  (WAbstractBackend::Stretch);
    _backend->setSpeed     (2.0);
    _backend->setTrackVideo(1);
    _backend->setTrackAudio(2);
    _backend->setSubtitle  ("a");

    WBackendAdjust adjust;

    adjust.enable = true;

    _backend->setAdjust(adjust);

    QVERIFY(waitMessages("OUTPUT:audio QUALITY:720 MODE:safe FILLMODE:stretch SPEED:2 VIDEO:1"
                         " AUDIO:2 SUBTITLE:a ADJUST:1,1,1,0,1,1"));
}

void TestHookOutput::options()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::SCREEN, QStringList() << "0" << "2");

    QTRY_COMPARE(_hook->screenCount(), 2);

    QSignalSpy spyVolume (_hook, SIGNAL(volumeChanged    ()));
    QSignalSpy spyScreen (_hook, SIGNAL(screenChanged    ()));
    QSignalSpy spyFull   (_hook, SIGNAL(fullScreenChanged()));
    QSignalSpy spyTag    (_hook, SIGNAL(videoTagChanged  ()));
    QSignalSpy spyStartup(_hook, SIGNAL(startupChanged   ()));

    for (int i = 0; i < 2; i++)
    {
        _hook->setVolume    (0.5);
        _hook->setScreen    (1);
        _hook->setFullScreen(true);
        _hook->setVideoTag  (true);
        _hook->setStartup   (true);
    }

    QCOMPARE(spyVolume .count(), 1);
    QCOMPARE(spyScreen .count(), 1);
    QCOMPARE(spyFull   .count(), 1);
    QCOMPARE(spyTag    .count(), 1);
    QCOMPARE(spyStartup.count(), 1);

    _hook->setScreen(-1);
    _hook->setScreen( 2);

    QCOMPARE(_hook->screen(), 1);

    QVERIFY(waitMessages("VOLUME:0.5 SCREEN:1 FULLSCREEN:1 VIDEOTAG:1 STARTUP:1"));
}

//-------------------------------------------------------------------------------------------------

void TestHookOutput::replies()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::STATE,     QStringList() << "playing");
    reply(WBroadcastReply::STATELOAD, QStringList() << "starting");
    reply(WBroadcastReply::VBML,      QStringList() << "1");
    reply(WBroadcastReply::LIVE,      QStringList() << "1");
    reply(WBroadcastReply::STARTED,   QStringList() << "0");
    reply(WBroadcastReply::TIME,      QStringList() << "10");
    reply(WBroadcastReply::DURATION,  QStringList() << "100");
    reply(WBroadcastReply::PROGRESS,  QStringList() << "0.5");
    reply(WBroadcastReply::OUTPUT,    QStringList() << "audio");
    reply(WBroadcastReply::QUALITY,   QStringList() << "720");
    reply(WBroadcastReply::CONTEXT,   QStringList() << "a" << "b");
    reply(WBroadcastReply::AMBIENT,   QStringList() << "c");
    reply(WBroadcastReply::CLEAR);

    // NOTE: The replies are in order, so we wait for the last one.
    QTRY_VERIFY(_hook->hasSetting("clear"));

    QVERIFY(_backend->isPlaying ());
    QVERIFY(_backend->isStarting());
    QVERIFY(_backend->isVbml    ());
    QVERIFY(_backend->isLive    ());

    QVERIFY(_backend->hasStarted() == false);

    QCOMPARE(_backend->currentTime  (), 10);
    QCOMPARE(_backend->duration     (), 100);
    QCOMPARE(_backend->progress     (), 0.5);
    QCOMPARE(_backend->outputActive (), WAbstractBackend::OutputAudio);
    QCOMPARE(_backend->qualityActive(), WAbstractBackend::Quality720);
    QCOMPARE(_backend->context      (), QString("a"));
    QCOMPARE(_backend->contextId    (), QString("b"));
    QCOMPARE(_backend->ambient      (), QString("c"));

    reply(WBroadcastReply::ENDED, QStringList() << "1");

    QTRY_VERIFY(_backend->hasEnded());
}

//-------------------------------------------------------------------------------------------------

void TestHookOutput::tracks()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::VIDEOS, QStringList() << "1" << "0|video|a" << "1|video|b");
    reply(WBroadcastReply::AUDIOS, QStringList() << "2" << "2|audio|c");

    QTRY_COMPARE(_backend->countAudios(), 1);

    QCOMPARE(_backend->countVideos(), 2);
    QCOMPARE(_backend->trackVideo (), 1);
    QCOMPARE(_backend->trackAudio (), 2);

    QCOMPARE(_backend->videoName(1), QString("b"));
    QCOMPARE(_backend->audioName(2), QString("c"));
}

void TestHookOutput::chapters()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::CHAPTERS, QStringList() << "0" << "a" << "b" << "10" << "c" << "");

    QTRY_COMPARE(_backend->chapters().count(), 2);

    WChapter chapter = _backend->chapters().last();

    QCOMPARE(chapter.time (), 10);
    QCOMPARE(chapter.title(), QString("c"));

    QCOMPARE(_backend->chapters().first().cover(), QString("b"));

    // NOTE: An invalid reply changes nothing.
    reply(WBroadcastReply::CHAPTERS, QStringList() << "0" << "a");
    reply(WBroadcastReply::CLEAR);

    QTRY_COMPARE(_hook->countSettings(), 1);

    QCOMPARE(_backend->chapters().count(), 2);

    reply(WBroadcastReply::CHAPTERS);

    QTRY_COMPARE(_backend->chapters().count(), 0);
}

void TestHookOutput::subtitles()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::SUBTITLES, QStringList() << "a" << "b" << "c" << "d");
    reply(WBroadcastReply::SUBTITLES, QStringList() << "a");
    reply(WBroadcastReply::CLEAR);

    QTRY_COMPARE(_hook->countSettings(), 1);

    // FIXME: The subtitles are not added to the list.
    QEXPECT_FAIL("", "Subtitles list", Continue);

    QCOMPARE(_backend->subtitles().count(), 2);
}

void TestHookOutput::screen()
{
    connectHook();

    if (QTest::currentTestFailed()) return;

    reply(WBroadcastReply::SCREEN, QStringList() << "1" << "3");

    QTRY_COMPARE(_hook->screenCount(), 3);

    QCOMPARE(_hook->screen(), 1);

    QVERIFY(_hook->hasSetting("screen"));

    reply(WBroadcastReply::SCREEN, QStringList() << "2" << "3");

    QTRY_COMPARE(_hook->screen(), 2);

    QSignalSpy spy(_hook, SIGNAL(settingsChanged()));

    reply(WBroadcastReply::SCREEN, QStringList() << "0" << "1");

    QTRY_COMPARE(_hook->screenCount(), 1);

    QCOMPARE(_hook->screen(), 0);

    QVERIFY(_hook->hasSetting("screen") == false);

    // FIXME: The signal is only sent when a setting is added.
    QEXPECT_FAIL("", "Settings signal", Continue);

    QCOMPARE(spy.count(), 1);
}

W_TEST(TestHookOutput)

#include "TestHookOutput.moc"
