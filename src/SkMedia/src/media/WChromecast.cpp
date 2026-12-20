//=================================================================================================
/*
    Copyright (C) 2015-2026 Sky kit authors. <http://omega.gg/Sky>

    Author: Benjamin Arnaud. <http://bunjee.me> <bunjee@omega.gg>

    This file is part of SkMedia.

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

#include "WChromecast.h"

#ifndef SK_NO_CHROMECAST

// Qt includes
#include <QCoreApplication>
#include <QSslSocket>
#include <QJsonDocument>
#include <QJsonArray>
#include <QTime>
#include <QtEndian>

// Sk includes
#include <WControllerFile>
#include <WControllerNetwork>
#include <WFfmpegRelay>
#include <WBackendSubtitle>

//-------------------------------------------------------------------------------------------------
// Static variables

// NOTE: The Cast v2 namespaces, and the Default Media Receiver.
static const char * CHROMECAST_CONNECTION = "urn:x-cast:com.google.cast.tp.connection";
static const char * CHROMECAST_HEARTBEAT  = "urn:x-cast:com.google.cast.tp.heartbeat";
static const char * CHROMECAST_RECEIVER   = "urn:x-cast:com.google.cast.receiver";
static const char * CHROMECAST_MEDIA      = "urn:x-cast:com.google.cast.media";

static const char * CHROMECAST_APPLICATION = "CC1AD845";

static const char * CHROMECAST_SENDER = "sender-0";
static const char * CHROMECAST_TARGET = "receiver-0";

// NOTE: As the player's, the time goes out every 250 milliseconds.
static const int CHROMECAST_TIME = 250;

// NOTE: We ping every 5 seconds, a device silent for 15 seconds is gone.
static const int CHROMECAST_BEAT    =  5000;
static const int CHROMECAST_TIMEOUT = 15000;

// NOTE: As the player's, an image stays on screen for 10 seconds.
static const int CHROMECAST_IMAGE = 10000;

// NOTE: The time a STOP has to reach the device once we're gone.
static const int CHROMECAST_STOP = 5000;

static const int CHROMECAST_TRACK = 1;

// NOTE: The generic metadata: a title and images.
static const int CHROMECAST_METADATA = 0;

// NOTE: A Cast message is 64 KB at most.
static const int CHROMECAST_MESSAGE = 65536;

//-------------------------------------------------------------------------------------------------
// Static functions

static void appendVarint(QByteArray * data, quint64 value)
{
    while (value >= 0x80)
    {
        data->append(char((value & 0x7f) | 0x80));

        value >>= 7;
    }

    data->append(char(value));
}

static void appendString(QByteArray * data, char tag, const QByteArray & string)
{
    data->append(tag);

    appendVarint(data, string.size());

    data->append(string);
}

static quint64 readVarint(const QByteArray & data, int * index)
{
    quint64 value = 0;

    int shift = 0;

    while (*index < data.size() && shift < 64)
    {
        uchar byte = data.at(*index);

        (*index)++;

        value |= quint64(byte & 0x7f) << shift;

        if ((byte & 0x80) == 0) break;

        shift += 7;
    }

    return value;
}

// NOTE: A CastMessage in protobuf, after its size in 4 bytes: the version, the source, the
//       destination, the namespace, the type of payload (a string) and the payload.
static QByteArray getMessage(const QString & destination, const char * name,
                             const QByteArray & payload)
{
    QByteArray message;

    message.append(char(0x08));
    message.append(char(0));

    appendString(&message, 0x12, CHROMECAST_SENDER);
    appendString(&message, 0x1a, destination.toUtf8());
    appendString(&message, 0x22, name);

    message.append(char(0x28));
    message.append(char(0));

    appendString(&message, 0x32, payload);

    // NOTE: The message goes after its size, in big endian.
    quint32 size = qToBigEndian<quint32>(message.size());

    return message.prepend(reinterpret_cast<const char *> (&size), sizeof(size));
}

static QString getTimeVtt(int msec)
{
    return QTime(0, 0).addMSecs(qMax(0, msec)).toString("HH:mm:ss.zzz");
}

//=================================================================================================
// WChromecastPrivate
//=================================================================================================

WChromecastPrivate::WChromecastPrivate(WChromecast * p) : WPrivate(p) {}

// NOTE: The device leaves the Default Media Receiver.
/* virtual */ WChromecastPrivate::~WChromecastPrivate()
{
    Q_Q(WChromecast);

    QObject::disconnect(socket, NULL, q, NULL);

    if (application.isEmpty() == false && socket->state() == QAbstractSocket::ConnectedState)
    {
        QJsonObject object;

        object.insert("sessionId", application);

        send(CHROMECAST_TARGET, CHROMECAST_RECEIVER, "STOP", object);

        // NOTE: The socket outlives us until the STOP is written, an abort drops it and the
        //       device plays on.
        socket->setParent(NULL);

        QObject::connect(socket, SIGNAL(disconnected()), socket, SLOT(deleteLater()));

        QTimer::singleShot(CHROMECAST_STOP, socket, SLOT(deleteLater()));

        socket->disconnectFromHost();

        return;
    }

    socket->abort();
}

//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::init(const WChromecastDevice & device)
{
    Q_Q(WChromecast);

    this->device = device;

    request     = 0;
    requestLoad = 0;

    launches = 0;

    media = -1;

    session = 0;

    image = false;

    at    = 0;
    start = 0;

    length = -1;

    started = false;
    ready   = false;
    loaded  = false;
    playing = false;

    currentTime = 0;

    transcode = 0;

    volume = 1.0;
    speed  = 1.0;

    subtitle = NULL;

    subtitled = false;

    relay = new WFfmpegRelay(q);

    // NOTE: The first Chromecast has no HEVC, as VLC's.
    QStringList codecs;

    codecs << "h264" << "vp8" << "vp9" << "aac" << "mp3" << "opus" << "vorbis";

    if (device.model != "Chromecast") codecs.append("hevc");

    relay->setCodecs(codecs);

    QObject::connect(relay, SIGNAL(ready(const QString &, int, int)),
                     q,     SLOT(onReady(const QString &, int, int)));

    QObject::connect(relay, SIGNAL(tracks(const QList<WBackendTrack> &, int, int, qreal)),
                     q,     SLOT(onTracks(const QList<WBackendTrack> &, int, int, qreal)));

    QObject::connect(relay, SIGNAL(error()), q, SLOT(onError()));

    timerTime.setInterval(CHROMECAST_TIME);
    timerBeat.setInterval(CHROMECAST_BEAT);

    QObject::connect(&timerTime, SIGNAL(timeout()), q, SLOT(onTime()));
    QObject::connect(&timerBeat, SIGNAL(timeout()), q, SLOT(onBeat()));

    // NOTE: The device has a certificate of its own, we don't verify it.
    socket = new QSslSocket(q);

    socket->setPeerVerifyMode(QSslSocket::VerifyNone);

    QObject::connect(socket, SIGNAL(encrypted()), q, SLOT(onEncrypted()));
    QObject::connect(socket, SIGNAL(readyRead()), q, SLOT(onRead     ()));

    QObject::connect(socket, SIGNAL(errorOccurred(QAbstractSocket::SocketError)),
                     q,      SLOT(onSocketError()));

    socket->connectToHostEncrypted(device.address.toString(), device.port);
}

//-------------------------------------------------------------------------------------------------
// Private functions
//-------------------------------------------------------------------------------------------------

// NOTE: As VLC's, a seek streams again from that time and loads it on the device.
void WChromecastPrivate::startRelay(int at)
{
    this->at = at;

    // NOTE: The time stays the one we asked until the relay gives its keyframe, so a restart
    //       before that (a seek) does not go back to the previous start.
    start = at;

    started = true;

    currentTime = 0;

    clearMedia();

    // NOTE: A lost connection opens again with the next stream, its status sends the LOAD.
    if (socket->state() == QAbstractSocket::UnconnectedState)
    {
        socket->connectToHostEncrypted(device.address.toString(), device.port);
    }

    relay->setTranscode((transcode > 0), (transcode > 1));

    relay->start(image ? 0 : at);
}

void WChromecastPrivate::clear()
{
    relay->stop();

    if (media != -1) sendMedia("STOP");

    started = false;

    clearMedia();

    session++;
}

void WChromecastPrivate::clearMedia()
{
    ready  = false;
    loaded = false;

    requestLoad = 0;

    media = -1;

    timerTime.stop();
}

// NOTE: The connection is gone, the next stream opens it again.
void WChromecastPrivate::clearConnection()
{
    timerBeat.stop();

    socket->abort();

    buffer.clear();

    clearApplication();
}

// NOTE: Our receiver is gone, the next stream launches it again. It's an error only when a stream
//       started.
void WChromecastPrivate::clearApplication()
{
    application = QString();
    transport   = QString();

    launches = 0;

    media = -1;

    if (started) post(WFfmpegPlayer::EventError);
}

//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::send(const QString & destination, const char * name,
                              const QString & type, QJsonObject object)
{
    object.insert("type", type);

    // NOTE: The receiver and media messages carry a request id.
    if (qstrcmp(name, CHROMECAST_RECEIVER) == 0 || qstrcmp(name, CHROMECAST_MEDIA) == 0)
    {
        request++;

        object.insert("requestId", request);
    }

    QByteArray payload = QJsonDocument(object).toJson(QJsonDocument::Compact);

    socket->write(getMessage(destination, name, payload));
}

void WChromecastPrivate::sendMedia(const QString & type, QJsonObject object)
{
    object.insert("mediaSessionId", media);

    send(transport, CHROMECAST_MEDIA, type, object);
}

void WChromecastPrivate::sendVolume()
{
    QJsonObject level;

    level.insert("level", volume);

    QJsonObject object;

    object.insert("volume", level);

    sendMedia("SET_VOLUME", object);
}

// NOTE: The url the device sees is the address it reaches us at.
void WChromecastPrivate::sendLoad()
{
    QHostAddress address = socket->localAddress();

    QJsonObject item;

    item.insert("contentId",   relay->url(address));
    item.insert("contentType", type);

    if (image)
    {
        item.insert("streamType", "NONE");
    }
    else if (length == -1)
    {
        item.insert("streamType", "LIVE");
    }
    else
    {
        item.insert("streamType", "BUFFERED");

        item.insert("duration", length / 1000.0);
    }

    QJsonObject metadata;

    metadata.insert("metadataType", CHROMECAST_METADATA);
    metadata.insert("title",        title);

    // NOTE: The device loads the cover itself.
    if (WControllerNetwork::urlIsHttp(cover))
    {
        QJsonObject image;

        image.insert("url", cover);

        metadata.insert("images", QJsonArray() << image);
    }

    item.insert("metadata", metadata);

    QJsonObject object;

    subtitled = hasSubtitle();

    if (subtitled)
    {
        QJsonObject track;

        track.insert("trackId",          CHROMECAST_TRACK);
        track.insert("type",             "TEXT");
        track.insert("subtype",          "SUBTITLES");
        track.insert("trackContentId",   relay->urlSubtitle(address));
        track.insert("trackContentType", "text/vtt");

        item.insert("tracks", QJsonArray() << track);

        // NOTE: The style of TextSubtitle, the receiver draws a black box by default.
        QJsonObject style;

        style.insert("foregroundColor",   "#DCDCDCFF");
        style.insert("backgroundColor",   "#00000000");
        style.insert("edgeType",          "OUTLINE");
        style.insert("edgeColor",         "#242424FF");
        style.insert("fontFamily",        "Arial");
        style.insert("fontGenericFamily", "SANS_SERIF");
        style.insert("fontStyle",         "BOLD");
        style.insert("windowType",        "NONE");
        style.insert("windowColor",       "#00000000");

        item.insert("textTrackStyle", style);

        object.insert("activeTrackIds", QJsonArray() << CHROMECAST_TRACK);
    }

    object.insert("media",        item);
    object.insert("autoplay",     playing);
    object.insert("currentTime",  0);
    object.insert("playbackRate", speed);

    send(transport, CHROMECAST_MEDIA, "LOAD", object);

    requestLoad = request;
}

// NOTE: We open the Default Media Receiver, its status gives the transport we talk to.
void WChromecastPrivate::launch()
{
    launches++;

    QJsonObject object;

    object.insert("appId", CHROMECAST_APPLICATION);

    send(CHROMECAST_TARGET, CHROMECAST_RECEIVER, "LAUNCH", object);
}

//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::applyMessage(const QByteArray & message)
{
    QByteArray name;
    QByteArray source;
    QByteArray payload;

    int index = 0;

    while (index < message.size())
    {
        quint64 tag = readVarint(message, &index);

        int wire = tag & 7;

        if (wire == 0)
        {
            readVarint(message, &index);

            continue;
        }

        if (wire != 2) return;

        quint64 size = readVarint(message, &index);

        if (size > quint64(message.size() - index)) return;

        QByteArray value = message.mid(index, size);

        index += size;

        int field = tag >> 3;

        if      (field == 2) source  = value;
        else if (field == 4) name    = value;
        else if (field == 6) payload = value;
    }

    QJsonObject object = QJsonDocument::fromJson(payload).object();

    QString type = object.value("type").toString();

    if (name == CHROMECAST_HEARTBEAT)
    {
        if (type == "PING") send(source, CHROMECAST_HEARTBEAT, "PONG");
    }
    else if (name == CHROMECAST_RECEIVER)
    {
        if (type == "LAUNCH_ERROR")
        {
            qWarning("WChromecastPrivate::applyMessage: Launch error %s.",
                     object.value("reason").toString().C_STR);

            // NOTE: A sleeping device might cancel while it wakes up so we try again once.
            if (launches < 2)
            {
                launch();
            }
            else clearApplication();

            return;
        }

        if (type != "RECEIVER_STATUS") return;

        QString id;

        QJsonArray array = object.value("status").toObject().value("applications").toArray();

        for (int i = 0; i < array.count(); i++)
        {
            QJsonObject item = array.at(i).toObject();

            if (item.value("appId").toString() != CHROMECAST_APPLICATION) continue;

            id = item.value("transportId").toString();

            application = item.value("sessionId").toString();

            break;
        }

        if (transport == id) return;

        // NOTE: Another sender took the device over.
        if (id.isEmpty())
        {
            clearApplication();

            return;
        }

        transport = id;

        send(transport, CHROMECAST_CONNECTION, "CONNECT");

        // NOTE: The receiver started again, its media session is gone.
        media = -1;

        if (ready) sendLoad();
    }
    else if (name == CHROMECAST_MEDIA)
    {
        int id = object.value("requestId").toInt();

        if (type == "MEDIA_STATUS")
        {
            QJsonArray array = object.value("status").toArray();

            for (int i = 0; i < array.count(); i++)
            {
                QJsonObject status = array.at(i).toObject();

                int mediaSession = status.value("mediaSessionId").toInt();

                // NOTE: The answer to our LOAD gives the media session.
                if (media == -1)
                {
                    if (id != requestLoad || requestLoad == 0) continue;

                    media = mediaSession;

                    requestLoad = 0;

                    // NOTE: As VLC's, the volume applies again to each stream.
                    if (volume != 1.0) sendVolume();
                }
                else if (mediaSession != media) continue;

                applyStatus(status);
            }
        }
        else if (type == "LOAD_FAILED" && id == requestLoad)
        {
            applyFallback();
        }
    }
}

void WChromecastPrivate::applyStatus(const QJsonObject & status)
{
    // NOTE: An image keeps the time on our clock.
    if (image)
    {
        if (loaded) return;

        loaded = true;

        setClock(playing);

        return;
    }

    QString state = status.value("playerState").toString();

    if (status.contains("currentTime"))
    {
        currentTime = status.value("currentTime").toDouble();

        clock.restart();
    }

    if (state == "IDLE")
    {
        QString reason = status.value("idleReason").toString();

        // NOTE: As VLC's, a stream the device fails to decode while playing falls back as well.
        if (reason == "ERROR")
        {
            applyFallback();
        }
        // NOTE: The media session finished, or another sender stopped it, there is nothing left
        //       to stop.
        else if (reason.isEmpty() == false)
        {
            media = -1;

            timerTime.stop();

            post(WFfmpegPlayer::EventEndReached);
        }
    }
    else if (state == "BUFFERING")
    {
        timerTime.stop();

        post(WFfmpegPlayer::EventBuffering, 0);
    }
    else
    {
        bool running = (state == "PLAYING");

        // NOTE: A pause or a play asked while the device loaded applies now.
        if (loaded == false && running != playing) sendMedia((playing) ? "PLAY" : "PAUSE");

        loaded = true;

        setClock(running);
    }
}

// NOTE: The time goes out now, then every 250 milliseconds while it runs.
void WChromecastPrivate::setClock(bool running)
{
    clock.restart();

    post(WFfmpegPlayer::EventTimeChanged, getTime());

    if (running)
    {
         timerTime.start();
    }
    else timerTime.stop();
}

// NOTE: As VLC's, a stream the device refuses goes again with the video transcoded, then with
//       the audio as well, from where it failed.
void WChromecastPrivate::applyFallback()
{
    if (transcode == 2 || started == false || image)
    {
        post(WFfmpegPlayer::EventError);

        return;
    }

    transcode++;

    qWarning("WChromecastPrivate::applyFallback: Transcoding at level %d.", transcode);

    startRelay((loaded) ? getTime() : at);
}

//-------------------------------------------------------------------------------------------------

int WChromecastPrivate::getTime() const
{
    int time = start + qRound(currentTime * 1000);

    if (timerTime.isActive()) time += qRound(clock.elapsed() * speed);

    // NOTE: The start of a stream with B frames is a little before zero.
    return qMax(0, time);
}

bool WChromecastPrivate::hasSubtitle() const
{
    return (subtitle && subtitle->d_func()->list.isEmpty() == false);
}

// NOTE: The cues from the start of the stream.
QByteArray WChromecastPrivate::getSubtitle() const
{
    QString data = "WEBVTT\n\n";

    foreach (const WBackendSubtitleData & cue, subtitle->d_func()->list)
    {
        if (cue.end <= start) continue;

        QString text = cue.text;

        text.replace("<br>", "\n");

        data.append(getTimeVtt(cue.start - start) + " --> " + getTimeVtt(cue.end - start)
                    + '\n' + text.trimmed() + "\n\n");
    }

    return data.toUtf8();
}

//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::post(WFfmpegPlayer::EventType type, const QVariant & value)
{
    QCoreApplication::postEvent(q_func(), new WFfmpegPlayerEvent(type, session, value));
}

//-------------------------------------------------------------------------------------------------
// Private slots
//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::onEncrypted()
{
    alive.start();

    timerBeat.start();

    send(CHROMECAST_TARGET, CHROMECAST_CONNECTION, "CONNECT");

    launch();
}

void WChromecastPrivate::onRead()
{
    alive.restart();

    buffer.append(socket->readAll());

    while (buffer.size() >= 4)
    {
        quint32 size = qFromBigEndian<quint32>(buffer.constData());

        if (size > CHROMECAST_MESSAGE)
        {
            qWarning("WChromecastPrivate::onRead: Invalid message size.");

            clearConnection();

            return;
        }

        if (buffer.size() < int(size) + 4) return;

        QByteArray message = buffer.mid(4, size);

        buffer.remove(0, size + 4);

        applyMessage(message);
    }
}

//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::onReady(const QString & type, int start, int duration)
{
    this->type = type;

    if (image)
    {
        this->start = at;

        length = CHROMECAST_IMAGE - at;
    }
    else
    {
        this->start = start;

        length = duration;
    }

    ready = true;

    if (hasSubtitle()) relay->setSubtitle(getSubtitle());

    if (length != -1) post(WFfmpegPlayer::EventLengthChanged, this->start + length);

    post(WFfmpegPlayer::EventPlaying);

    if (transport.isEmpty() == false)
    {
        sendLoad();
    }
    else if (launches == 0 && socket->isEncrypted()) launch();
}

void WChromecastPrivate::onTracks(const QList<WBackendTrack> & tracks, int trackVideo,
                                  int trackAudio, qreal frameRate)
{
    Q_Q(WChromecast);

    QCoreApplication::postEvent(q, new WFfmpegTracksEvent(session, tracks, trackVideo,
                                                          trackAudio, frameRate));
}

void WChromecastPrivate::onError()
{
    post(WFfmpegPlayer::EventError);
}

void WChromecastPrivate::onSocketError()
{
    qWarning("WChromecastPrivate::onSocketError: %s.", socket->errorString().C_STR);

    clearConnection();
}

// NOTE: The tracks are fixed at LOAD, the stream restarts when they change. Before the relay is
//       ready, it takes the subtitle with its start.
void WChromecastPrivate::onSubtitle()
{
    if (ready && (subtitled || hasSubtitle())) startRelay(getTime());
}

//-------------------------------------------------------------------------------------------------

void WChromecastPrivate::onTime()
{
    int time = getTime();

    if (image && time >= CHROMECAST_IMAGE)
    {
        timerTime.stop();

        post(WFfmpegPlayer::EventEndReached);

        return;
    }

    post(WFfmpegPlayer::EventTimeChanged, time);
}

void WChromecastPrivate::onBeat()
{
    if (alive.elapsed() > CHROMECAST_TIMEOUT)
    {
        qWarning("WChromecastPrivate::onBeat: The device does not answer.");

        clearConnection();

        return;
    }

    send(CHROMECAST_TARGET, CHROMECAST_HEARTBEAT, "PING");

    if (media != -1) sendMedia("GET_STATUS");
}

//=================================================================================================
// WChromecast
//=================================================================================================

WChromecast::WChromecast(const WChromecastDevice & device, QObject * parent)
    : QObject(parent), WPrivatable(new WChromecastPrivate(this))
{
    Q_D(WChromecast); d->init(device);
}

//-------------------------------------------------------------------------------------------------
// Interface
//-------------------------------------------------------------------------------------------------

void WChromecast::setSource(const QString & url, const QString     & audio,
                                                 const QStringList & options, bool loop)
{
    Q_D(WChromecast);

    d->clear();

    if (d->url != url)
    {
        d->url = url;

        d->transcode = 0;
    }

    d->relay->setSource(url, audio, options, loop);

    d->image = WControllerFile::urlIsImage(url);
}

void WChromecast::play(int at)
{
    Q_D(WChromecast);

    d->playing = true;

    if (d->started == false || at > 0)
    {
        d->startRelay(at);

        return;
    }

    if (d->image)
    {
        if (d->loaded && d->timerTime.isActive() == false) d->setClock(true);
    }
    else if (d->media != -1) d->sendMedia("PLAY");
}

void WChromecast::pause()
{
    Q_D(WChromecast);

    d->playing = false;

    if (d->loaded == false) return;

    if (d->image)
    {
        if (d->timerTime.isActive()) d->currentTime += d->clock.elapsed() * d->speed / 1000.0;

        d->setClock(false);
    }
    else if (d->media != -1) d->sendMedia("PAUSE");
}

void WChromecast::stop()
{
    Q_D(WChromecast);

    d->clear();
}

void WChromecast::seek(int msec)
{
    Q_D(WChromecast);

    if (d->started) d->startRelay(msec);
}

void WChromecast::setVolume(int percent)
{
    Q_D(WChromecast);

    d->volume = percent / 100.0;

    if (d->media != -1) d->sendVolume();
}

// NOTE: The time goes on from now at the new speed.
void WChromecast::setSpeed(qreal speed)
{
    Q_D(WChromecast);

    if (d->timerTime.isActive())
    {
        d->currentTime += d->clock.elapsed() * d->speed / 1000.0;

        d->clock.restart();
    }

    d->speed = speed;

    if (d->media == -1) return;

    QJsonObject object;

    object.insert("playbackRate", speed);

    d->sendMedia("SET_PLAYBACK_RATE", object);
}

// NOTE: A device without a screen plays the audio alone.
void WChromecast::setOutput(WAbstractBackend::Output output)
{
    Q_D(WChromecast);

    if (d->device.video)
    {
         d->relay->setOutput(output);
    }
    else d->relay->setOutput(WAbstractBackend::OutputAudio);
}

void WChromecast::setProxy(const QString & host, const QString & password)
{
    Q_D(WChromecast);

    d->relay->setProxy(host, password);
}

void WChromecast::clearProxy()
{
    Q_D(WChromecast);

    d->relay->clearProxy();
}

bool WChromecast::setQuality(int height)
{
    Q_D(WChromecast);

    return d->relay->setQuality(height);
}

bool WChromecast::setTracks(int idVideo, int idAudio)
{
    Q_D(WChromecast);

    return d->relay->setTracks(idVideo, idAudio);
}

// NOTE: The subtitle loads as the backend's, its cues go to the device with the next start.
void WChromecast::setSubtitle(const QString & url)
{
    Q_D(WChromecast);

    if (url.isEmpty())
    {
        delete d->subtitle;

        d->subtitle = NULL;

        d->onSubtitle();

        return;
    }

    if (d->subtitle == NULL)
    {
        d->subtitle = new WBackendSubtitle(this);

        connect(d->subtitle, SIGNAL(loaded(bool)), this, SLOT(onSubtitle()));
    }

    d->subtitle->setSource(url);
}

void WChromecast::setMetadata(const QString & title, const QString & cover)
{
    Q_D(WChromecast);

    d->title = title;
    d->cover = cover;
}

//-------------------------------------------------------------------------------------------------

QImage WChromecast::getFrame()
{
    Q_D(WChromecast);

    return d->relay->getFrame(d->getTime() - d->start);
}

QImage WChromecast::getFrameGray()
{
    Q_D(WChromecast);

    return d->relay->getFrameGray(d->getTime() - d->start);
}

//-------------------------------------------------------------------------------------------------
// Events
//-------------------------------------------------------------------------------------------------

// NOTE: The events go to the backend, our parent, unless they come from a previous source.
/* virtual */ bool WChromecast::event(QEvent * event)
{
    QEvent::Type type = event->type();

    if (type < static_cast<QEvent::Type> (WFfmpegPlayer::EventPlaying)
        ||
        type > static_cast<QEvent::Type> (WFfmpegPlayer::EventDelete))
    {
        return QObject::event(event);
    }

    Q_D(WChromecast);

    if (static_cast<WFfmpegPlayerEvent *> (event)->session == d->session && parent())
    {
        QCoreApplication::sendEvent(parent(), event);
    }

    return true;
}

#endif // SK_NO_CHROMECAST
