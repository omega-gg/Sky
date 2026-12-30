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
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSslCertificate>
#include <QSslKey>
#include <QSslSocket>
#include <QTcpServer>
#include <QtEndian>

// Sk includes
#include <WChromecast>
#include <WControllerFile>
#include <WControllerMedia>
#include <WControllerPlaylist>
#include <WFfmpegPlayer>
#include <WLoaderNetwork>

// Test includes
#include <Test.h>
#include <TestServer.h>
#include <TestWave.h>

// NOTE macOS: A TLS server needs the keychain of the user.
#if defined(SK_NO_CHROMECAST) == false && defined(Q_OS_MACOS) == false

//-------------------------------------------------------------------------------------------------
// Static variables

static const char * CONNECTION = "urn:x-cast:com.google.cast.tp.connection";
static const char * HEARTBEAT  = "urn:x-cast:com.google.cast.tp.heartbeat";
static const char * RECEIVER   = "urn:x-cast:com.google.cast.receiver";
static const char * MEDIA      = "urn:x-cast:com.google.cast.media";

// NOTE: This certificate and its key are only for this test.
static const char * CERTIFICATE =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIBdjCCARugAwIBAgIUZVyUHMXlSnE/GDSV56MdnpKKSvQwCgYIKoZIzj0EAwIw\n"
    "DzENMAsGA1UEAwwEdGVzdDAgFw0yNjEyMzAxMDQzMzBaGA8yMTI2MTIwNjEwNDMz\n"
    "MFowDzENMAsGA1UEAwwEdGVzdDBZMBMGByqGSM49AgEGCCqGSM49AwEHA0IABCba\n"
    "PAMBi7oJurcgV7gDHwV9MnhLvz9GT7TKq6hjbPXYLqNCfO2abXgpmUeA9ADACs7u\n"
    "KG/qAxfCeev9hwD/9LKjUzBRMB0GA1UdDgQWBBT0n8UytXeoB2/Vwi+Ck0WplxG9\n"
    "hTAfBgNVHSMEGDAWgBT0n8UytXeoB2/Vwi+Ck0WplxG9hTAPBgNVHRMBAf8EBTAD\n"
    "AQH/MAoGCCqGSM49BAMCA0kAMEYCIQD9NoDjuDe2B5MAasX/vAI8MLRPnC1/qzV5\n"
    "/2J3X8YY+gIhAMzAyRhxpWZGmWXzdT0kZOY1LiLWSb2N6/s7Fbn5bY//\n"
    "-----END CERTIFICATE-----\n";

static const char * KEY =
    "-----BEGIN PRIVATE KEY-----\n"
    "MIGHAgEAMBMGByqGSM49AgEGCCqGSM49AwEHBG0wawIBAQQgaGtpS4uucoM85eop\n"
    "sFnFdFqMbeP5GHYHmLOJRINpQK6hRANCAAQm2jwDAYu6Cbq3IFe4Ax8FfTJ4S78/\n"
    "Rk+0yquoY2z12C6jQnztmm14KZlHgPQAwArO7ihv6gMXwnnr/YcA//Sy\n"
    "-----END PRIVATE KEY-----\n";

//-------------------------------------------------------------------------------------------------
// TestDevice
//-------------------------------------------------------------------------------------------------

// NOTE: A small Chromecast on the local host. It stores the messages that it gets and answers when
//       we ask it to.
class TestDevice : public QTcpServer
{
public:
    TestDevice()
    {
        socket = NULL;

        listen(QHostAddress::LocalHost);
    }

public: // Interface
    void send(const char * name, const QJsonObject & object, const QByteArray & source = "device")
    {
        QByteArray payload = QJsonDocument(object).toJson(QJsonDocument::Compact);

        QByteArray message = QByteArray("\x08\x00", 2) + getField(0x12, source)
                                                      + getField(0x1a, "sender-0")
                                                      + getField(0x22, name)
                                                      + QByteArray("\x28\x00", 2)
                                                      + getField(0x32, payload);

        quint32 size = qToBigEndian<quint32>(message.size());

        socket->write(reinterpret_cast<const char *> (&size), 4);

        socket->write(message);
    }

    // NOTE: The application is running, or not when the id is empty.
    void sendReceiver(const QString & id)
    {
        QJsonArray applications;

        // NOTE: This one is not ours.
        applications << QJsonObject { { "appId", "other" }, { "transportId", "none" } };

        if (id.isEmpty() == false)
        {
            applications << QJsonObject { { "appId", "CC1AD845" }, { "transportId", id },
                                          { "sessionId", "session" } };
        }

        send(RECEIVER, QJsonObject { { "type", "RECEIVER_STATUS" }, { "status",
             QJsonObject { { "applications", applications } } } });
    }

    void sendMedia(const QString & state, qreal time = 0, const QString & reason = QString(),
                   int session = 1)
    {
        QJsonObject status { { "mediaSessionId", session }, { "playerState", state },
                             { "currentTime", time } };

        if (reason.isEmpty() == false) status.insert("idleReason", reason);

        send(MEDIA, QJsonObject { { "type", "MEDIA_STATUS" }, { "requestId", request },
                                  { "status", QJsonArray { status } } });
    }

    // NOTE: The types since the last time, without the heartbeats and the statuses.
    QString text()
    {
        QString string = types.join(' ');

        types.clear();

        return string;
    }

protected: // QTcpServer reimplementation
    /* virtual */ void incomingConnection(qintptr handle)
    {
        socket = new QSslSocket(this);

        socket->setSocketDescriptor(handle);

        socket->setLocalCertificate(QSslCertificate(CERTIFICATE));

        socket->setPrivateKey(QSslKey(KEY, QSsl::Ec));

        socket->setPeerVerifyMode(QSslSocket::VerifyNone);

        connect(socket, &QSslSocket::readyRead, this, [this]() { onRead(); });

        socket->startServerEncryption();
    }

private: // Functions
    // NOTE: A string field in protobuf, with a size of 2 bytes at most.
    QByteArray getField(char tag, const QByteArray & string)
    {
        int size = string.size();

        QByteArray data(1, tag);

        if (size > 127)
        {
            data.append(char(size | 0x80));

            size >>= 7;
        }

        return data + char(size) + string;
    }

    void onRead()
    {
        buffer.append(socket->readAll());

        while (buffer.size() > 4)
        {
            int size = qFromBigEndian<quint32>(buffer.constData());

            if (buffer.size() < size + 4) return;

            QByteArray message = buffer.mid(4, size);

            buffer.remove(0, size + 4);

            // NOTE: The payload is the last field and the only one with a '{'.
            QByteArray payload = message.mid(message.indexOf('{'));

            QJsonObject object = QJsonDocument::fromJson(payload).object();

            QString type = object.value("type").toString();

            if (type == "PING" || type == "GET_STATUS") continue;

            types.append(type);

            last = object;

            if (type == "LOAD") request = object.value("requestId").toInt();
        }
    }

public: // Variables
    QSslSocket * socket;

    QByteArray buffer;

    QStringList types;

    // NOTE: The last message, and the id of the last LOAD.
    QJsonObject last;

    int request;
};

//-------------------------------------------------------------------------------------------------
// TestParent
//-------------------------------------------------------------------------------------------------

// NOTE: The Chromecast sends its events to its parent.
class TestParent : public QObject
{
public:
    TestParent()
    {
        time = -1;
    }

protected: // QObject reimplementation
    /* virtual */ bool event(QEvent * event)
    {
        int type = event->type();

        if (type < WFfmpegPlayer::EventPlaying || type > WFfmpegPlayer::EventDelete)
        {
            return QObject::event(event);
        }

        QVariant value = static_cast<WFfmpegPlayerEvent *> (event)->value;

        if      (type == WFfmpegPlayer::EventPlaying)       events.append("playing");
        else if (type == WFfmpegPlayer::EventBuffering)     events.append("buffering");
        else if (type == WFfmpegPlayer::EventEndReached)    events.append("end");
        else if (type == WFfmpegPlayer::EventError)         events.append("error");
        else if (type == WFfmpegPlayer::EventTracks)        events.append("tracks");
        else if (type == WFfmpegPlayer::EventLengthChanged) length = value.toInt();
        else if (type == WFfmpegPlayer::EventTimeChanged)   time   = value.toInt();

        return true;
    }

public: // Variables
    QStringList events;

    int length;
    int time;
};

//-------------------------------------------------------------------------------------------------
// TestChromecast
//-------------------------------------------------------------------------------------------------

class TestChromecast : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void init   ();
    void cleanup();

    void connection();

    void play       ();
    void playLate   ();
    void playInvalid();
    void pause      ();
    void pauseLoad  ();
    void seek       ();
    void end        ();
    void buffering  ();
    void stop       ();

    void volume();
    void speed ();

    void metadata();
    void image   ();

    void subtitle();

    void fallback      ();
    void fallbackPlay  ();
    void launchError   ();
    void takeover      ();
    void takeoverIdle  ();
    void otherSession  ();
    void ping          ();
    void invalidMessage();
    void disconnection ();

    void frame();

    void deleteLoaded();

private: // Functions
    // NOTE: This waits for these messages.
    bool wait(const QString & types);

    // NOTE: This waits until the last message of the device is read.
    bool synchronize();

    // NOTE: This plays our file until the device gets it.
    bool load();

private: // Variables
    TestServer * _server;
    TestDevice * _device;

    TestParent * _parent;

    WChromecast * _chromecast;

    QTemporaryDir _dir;

    QString _url;
};

//-------------------------------------------------------------------------------------------------
// Functions
//-------------------------------------------------------------------------------------------------

bool TestChromecast::wait(const QString & types)
{
    for (int i = 0; i < 1000 && _device->types.join(' ') != types; i++)
    {
        QTest::qWait(5);
    }

    return (_device->text() == types);
}

bool TestChromecast::synchronize()
{
    _device->send(HEARTBEAT, QJsonObject { { "type", "PING" } });

    for (int i = 0; i < 1000 && _device->types.contains("PONG") == false; i++)
    {
        QTest::qWait(5);
    }

    return _device->types.removeOne("PONG");
}

bool TestChromecast::load()
{
    _chromecast->setSource(_url);

    _chromecast->play();

    return wait("LOAD");
}

//-------------------------------------------------------------------------------------------------
// Tests
//-------------------------------------------------------------------------------------------------

void TestChromecast::initTestCase()
{
    if (WControllerPlaylist::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerPlaylist);
    }

    if (WControllerMedia::instance()->isCreated() == false)
    {
        W_CREATE_CONTROLLER(WControllerMedia);
    }

    QString path = _dir.path() + "/a.wav";

    QVERIFY(WControllerFile::writeFile(path, createWave(20000)));

    _url = WControllerFile::fileUrl(path);
}

void TestChromecast::init()
{
    _server = new TestServer;
    _device = new TestDevice;
    _parent = new TestParent;

    WChromecastDevice device;

    device.id   = "test";
    device.name = "test";

    device.address = QHostAddress(QHostAddress::LocalHost);

    device.port = _device->serverPort();

    device.video = true;

    _chromecast = new WChromecast(device, _parent);

    QVERIFY(wait("CONNECT LAUNCH"));

    QCOMPARE(_device->last.value("appId").toString(), QString("CC1AD845"));

    _device->sendReceiver("transport");

    QVERIFY(wait("CONNECT"));
}

void TestChromecast::cleanup()
{
    delete _parent;
    delete _device;
    delete _server;
}

//-------------------------------------------------------------------------------------------------

// NOTE: The device can repeat its status.
void TestChromecast::connection()
{
    _device->sendReceiver("transport");

    QVERIFY(synchronize());

    QCOMPARE(_device->text(), QString());

    QCOMPARE(_parent->events, QStringList());
}

//-------------------------------------------------------------------------------------------------

void TestChromecast::play()
{
    QVERIFY(load());

    QJsonObject media = _device->last.value("media").toObject();

    QVERIFY(media.value("contentId").toString().startsWith("http://127.0.0.1:"));

    QCOMPARE(media.value("streamType").toString(), QString("BUFFERED"));

    QCOMPARE(media.value("duration").toDouble(), 20.0);

    QVERIFY(_device->last.value("autoplay").toBool());

    QVERIFY(_device->last.contains("activeTrackIds") == false);

    QVERIFY(_parent->events.contains("playing"));
    QVERIFY(_parent->events.contains("tracks"));

    QCOMPARE(_parent->length, 20000);

    _device->sendMedia("PLAYING", 1.5);

    QTRY_VERIFY(_parent->time >= 1500);

    // NOTE: The time goes on without the device.
    QTRY_VERIFY(_parent->time >= 1700);

    QVERIFY(_parent->time < 5000);
}

// NOTE: The device is ready after the stream.
void TestChromecast::playLate()
{
    _device->sendReceiver(QString());

    QVERIFY(synchronize());

    _chromecast->setSource(_url);

    _chromecast->play();

    QVERIFY(wait("LAUNCH"));

    _device->sendReceiver("transportB");

    QVERIFY(wait("CONNECT LOAD"));
}

void TestChromecast::playInvalid()
{
    _chromecast->setSource("file:///none.wav");

    _chromecast->play();

    QTRY_VERIFY(_parent->events.contains("error"));

    QCOMPARE(_device->text(), QString());
}

void TestChromecast::pause()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING", 1.0);

    QTRY_VERIFY(_parent->time >= 1000);

    _chromecast->pause();

    QVERIFY(wait("PAUSE"));

    QCOMPARE(_device->last.value("mediaSessionId").toInt(), 1);

    _device->sendMedia("PAUSED", 2.0);

    QTRY_COMPARE(_parent->time, 2000);

    QTest::qWait(300);

    QCOMPARE(_parent->time, 2000);

    _chromecast->play();

    QVERIFY(wait("PLAY"));
}

// NOTE: We pause while the device loads.
void TestChromecast::pauseLoad()
{
    QVERIFY(load());

    _chromecast->pause();

    _device->sendMedia("PLAYING");

    QVERIFY(wait("PAUSE"));
}

void TestChromecast::seek()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING", 1.0);

    QTRY_VERIFY(_parent->time >= 1000);

    _chromecast->seek(10000);

    QVERIFY(wait("LOAD"));

    // NOTE: The new stream starts there.
    QVERIFY(qAbs(_device->last.value("media").toObject().value("duration").toDouble() - 10) < 0.5);

    _device->sendMedia("PLAYING", 1.0, QString(), 2);

    QTRY_VERIFY(_parent->time > 10500 && _parent->time < 13000);
}

void TestChromecast::end()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING", 1.0);

    QTRY_VERIFY(_parent->time >= 1000);

    _device->sendMedia("IDLE", 20.0, "FINISHED");

    QTRY_COMPARE(_parent->events.last(), QString("end"));

    // NOTE: There is nothing to stop on the device.
    _chromecast->stop();

    QVERIFY(synchronize());

    QCOMPARE(_device->text(), QString());
}

void TestChromecast::buffering()
{
    QVERIFY(load());

    _device->sendMedia("BUFFERING", 1.0);

    QTRY_COMPARE(_parent->events.last(), QString("buffering"));

    QTest::qWait(300);

    QCOMPARE(_parent->time, -1);
}

void TestChromecast::stop()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING", 1.0);

    QTRY_VERIFY(_parent->time >= 1000);

    _chromecast->stop();

    QVERIFY(wait("STOP"));

    int time = _parent->time;

    QTest::qWait(300);

    QCOMPARE(_parent->time, time);
}

//-------------------------------------------------------------------------------------------------

void TestChromecast::volume()
{
    _chromecast->setVolume(50);

    QVERIFY(load());

    _device->sendMedia("PLAYING");

    // NOTE: The volume goes with each stream.
    QVERIFY(wait("SET_VOLUME"));

    QCOMPARE(_device->last.value("volume").toObject().value("level").toDouble(), 0.5);

    _chromecast->setVolume(100);

    QVERIFY(wait("SET_VOLUME"));

    QCOMPARE(_device->last.value("volume").toObject().value("level").toDouble(), 1.0);
}

void TestChromecast::speed()
{
    _chromecast->setSpeed(2.0);

    QVERIFY(load());

    QCOMPARE(_device->last.value("playbackRate").toDouble(), 2.0);

    _device->sendMedia("PLAYING", 1.0);

    QTRY_VERIFY(_parent->time >= 1000);

    _chromecast->setSpeed(0.5);

    QVERIFY(wait("SET_PLAYBACK_RATE"));

    QCOMPARE(_device->last.value("playbackRate").toDouble(), 0.5);
}

//-------------------------------------------------------------------------------------------------

void TestChromecast::metadata()
{
    _chromecast->setMetadata("title", "http://a.gg/a.png");

    QVERIFY(load());

    QJsonObject metadata = _device->last.value("media").toObject().value("metadata").toObject();

    QCOMPARE(metadata.value("title").toString(), QString("title"));

    QCOMPARE(metadata.value("images").toArray().first().toObject().value("url").toString(),
             QString("http://a.gg/a.png"));

    // NOTE: The device can't load a local cover.
    _chromecast->setMetadata("title", "file:///a.png");

    _chromecast->seek(1000);

    QVERIFY(wait("LOAD"));

    metadata = _device->last.value("media").toObject().value("metadata").toObject();

    QVERIFY(metadata.contains("images") == false);
}

void TestChromecast::image()
{
    QString path = _dir.path() + "/a.png";

    QImage image(4, 4, QImage::Format_RGB32);

    image.fill(Qt::red);

    QVERIFY(image.save(path));

    _chromecast->setSource(WControllerFile::fileUrl(path));

    _chromecast->play();

    QVERIFY(wait("LOAD"));

    QJsonObject media = _device->last.value("media").toObject();

    QCOMPARE(media.value("streamType") .toString(), QString("NONE"));
    QCOMPARE(media.value("contentType").toString(), QString("image/png"));

    QCOMPARE(_parent->length, 10000);

    _device->sendMedia("PAUSED");

    // NOTE: The time is ours.
    QTRY_VERIFY(_parent->time > 200);

    _chromecast->pause();

    QTest::qWait(10);

    int time = _parent->time;

    QTest::qWait(300);

    QCOMPARE(_parent->time, time);

    _chromecast->play();

    QTRY_VERIFY(_parent->time > time);

    _chromecast->seek(9900);

    QVERIFY(wait("LOAD"));

    _device->sendMedia("PLAYING", 0, QString(), 2);

    QTRY_COMPARE(_parent->events.last(), QString("end"));
}

//-------------------------------------------------------------------------------------------------

void TestChromecast::subtitle()
{
    _server->add("/a.srt", "1\n00:00:01,000 --> 00:00:02,000\na\nb\n\n"
                           "2\n00:00:12,000 --> 00:00:13,500\nc\n\n");

    QVERIFY(load());

    _device->sendMedia("PLAYING");

    QTRY_VERIFY(_parent->time >= 0);

    // NOTE: The stream starts again with the subtitles.
    _chromecast->setSubtitle(_server->url("/a.srt"));

    QVERIFY(wait("LOAD"));

    QCOMPARE(_device->last.value("activeTrackIds").toArray().first().toInt(), 1);

    QString url = _device->last.value("media").toObject()
                               .value("tracks").toArray().first().toObject()
                               .value("trackContentId").toString();

    QNetworkAccessManager manager;

    QNetworkReply * reply = manager.get(QNetworkRequest(QUrl(url)));

    QTRY_VERIFY(reply->isFinished());

    QByteArray data = reply->readAll();

    delete reply;

    QVERIFY(data.startsWith("WEBVTT\n\n"));

    QVERIFY(data.contains("\na\nb\n\n"));
    QVERIFY(data.contains("\nc\n\n"));

    _chromecast->setSubtitle(QString());

    QVERIFY(wait("LOAD"));

    QVERIFY(_device->last.contains("activeTrackIds") == false);
}

//-------------------------------------------------------------------------------------------------

// NOTE: We try to transcode the video, then the audio, before we give up.
void TestChromecast::fallback()
{
    QVERIFY(load());

    for (int i = 0; i < 2; i++)
    {
            _device->send(MEDIA, QJsonObject { { "type", "LOAD_FAILED" },
                                           { "requestId", _device->request } });

        QVERIFY(wait("LOAD"));

        QVERIFY(_parent->events.contains("error") == false);
    }

    _device->send(MEDIA, QJsonObject { { "type", "LOAD_FAILED" },
                                       { "requestId", _device->request } });

    QTRY_COMPARE(_parent->events.last(), QString("error"));
}

// NOTE: We continue from where it failed.
void TestChromecast::fallbackPlay()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING", 5.0);

    QTRY_VERIFY(_parent->time >= 5000);

    _device->sendMedia("IDLE", 5.0, "ERROR");

    QVERIFY(wait("LOAD"));

    QVERIFY(qAbs(_device->last.value("media").toObject().value("duration").toDouble() - 15) < 0.5);
}

// NOTE: We launch it again once.
void TestChromecast::launchError()
{
    _device->sendReceiver(QString());

    QVERIFY(synchronize());

    _chromecast->setSource(_url);

    _chromecast->play();

    QVERIFY(wait("LAUNCH"));

    QJsonObject object { { "type", "LAUNCH_ERROR" }, { "reason", "CANCELLED" } };

    _device->send(RECEIVER, object);

    QVERIFY(wait("LAUNCH"));

    QVERIFY(_parent->events.contains("error") == false);

    _device->send(RECEIVER, object);

    QTRY_COMPARE(_parent->events.last(), QString("error"));
}

// NOTE: Another application takes the device.
void TestChromecast::takeover()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING");

    QTRY_VERIFY(_parent->time >= 0);

    _device->sendReceiver(QString());

    QTRY_COMPARE(_parent->events.last(), QString("error"));
}

// NOTE: This is not an error when we don't play.
void TestChromecast::takeoverIdle()
{
    _device->sendReceiver(QString());

    QVERIFY(synchronize());

    QCOMPARE(_parent->events, QStringList());
}

// NOTE: This media is not ours.
void TestChromecast::otherSession()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING", 1.0);

    QTRY_VERIFY(_parent->time >= 1000);

    _device->sendMedia("PLAYING", 15.0, QString(), 2);

    QTest::qWait(300);

    QVERIFY(_parent->time < 10000);
}

void TestChromecast::ping()
{
    _device->send(HEARTBEAT, QJsonObject { { "type", "PING" } });

    QVERIFY(wait("PONG"));
}

void TestChromecast::invalidMessage()
{
    QVERIFY(load());

    // NOTE: These have no meaning for us.
    _device->send(CONNECTION, QJsonObject { { "type", "CLOSE" } });

    _device->socket->write(QByteArray("\x00\x00\x00\x03\x32\x50\x00", 7));
    _device->socket->write(QByteArray("\x00\x00\x00\x02\x35\x00", 6));

    QVERIFY(synchronize());

    QVERIFY(_parent->events.contains("error") == false);

    // NOTE: This one is too long.
    _device->socket->write(QByteArray("\x00\x10\x00\x00", 4));

    QTRY_COMPARE(_parent->events.last(), QString("error"));
}

// NOTE: We connect again with the next stream.
void TestChromecast::disconnection()
{
    QVERIFY(load());

    _device->socket->abort();

    QTRY_COMPARE(_parent->events.last(), QString("error"));

    _chromecast->seek(1000);

    QVERIFY(wait("CONNECT LAUNCH"));

    _device->sendReceiver("transport");

    QVERIFY(wait("CONNECT LOAD"));
}

//-------------------------------------------------------------------------------------------------

// NOTE: There is no video in our file.
void TestChromecast::frame()
{
    QVERIFY(_chromecast->getFrame().isNull());

    QVERIFY(load());

    QVERIFY(_chromecast->getFrame    ().isNull());
    QVERIFY(_chromecast->getFrameGray().isNull());
}

// NOTE: The device gets the last message even when we are gone.
void TestChromecast::deleteLoaded()
{
    QVERIFY(load());

    _device->sendMedia("PLAYING");

    QTRY_VERIFY(_parent->time >= 0);

    delete _chromecast;

    QVERIFY(wait("STOP"));

    QCOMPARE(_device->last.value("sessionId").toString(), QString("session"));
}

W_TEST(TestChromecast)

#include "TestChromecast.moc"

#endif
