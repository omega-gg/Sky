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

#ifndef WCHROMECAST_P_H
#define WCHROMECAST_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QTimer>
#include <QElapsedTimer>
#include <QJsonObject>

// Sk includes
#include <WFfmpegPlayer>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_CHROMECAST

// Forward declarations
class QSslSocket;
class WFfmpegRelay;
class WBackendSubtitle;

//-------------------------------------------------------------------------------------------------
// WChromecastPrivate
//-------------------------------------------------------------------------------------------------

class SK_MEDIA_EXPORT WChromecastPrivate : public WPrivate
{
public:
    WChromecastPrivate(WChromecast * p);

    /* virtual */ ~WChromecastPrivate();

    void init(const WChromecastDevice & device);

public: // Functions
    void startRelay(int at);

    void clear();

    void clearMedia();

    void clearConnection();
    void clearApplication();

    void send(const QString & destination, const char * name, const QString & type,
              QJsonObject object = QJsonObject());

    void sendMedia(const QString & type, QJsonObject object = QJsonObject());

    void sendVolume();

    void sendLoad();

    void launch();

    void applyMessage(const QByteArray & message);

    void applyStatus(const QJsonObject & status);

    void applyFallback();

    void setClock(bool running);

    int getTime() const;

    bool hasSubtitle() const;

    QByteArray getSubtitle() const;

    void post(WFfmpegPlayer::EventType type, const QVariant & value = QVariant());

public: // Slots
    void onEncrypted();
    void onRead     ();

    void onReady(const QString & type, int start, int duration);

    void onTracks(const QList<WBackendTrack> & tracks, int trackVideo, int trackAudio,
                  qreal frameRate);

    void onError      ();
    void onSocketError();

    void onSubtitle();

    void onTime();
    void onBeat();

public: // Variables
    WChromecastDevice device;

    QSslSocket * socket;

    QByteArray buffer;

    QString transport;
    QString application;

    int request;
    int requestLoad;

    // NOTE: The media session of the current stream, -1 until the device loads it.
    int media;

    WFfmpegRelay * relay;

    int session;

    QString url;

    bool image;

    // NOTE: The time we started the stream at, and the one it really starts at.
    int at;
    int start;

    int length;

    QString type;

    bool started;
    bool ready;
    bool loaded;
    bool playing;

    qreal currentTime;

    // NOTE: While timerTime runs the device plays, the time goes on from its last status.
    QElapsedTimer clock;

    // NOTE: 0 copies what the device decodes, 1 transcodes the video, 2 the audio as well.
    int transcode;

    qreal volume;

    WBackendSubtitle * subtitle;

    // NOTE: The last LOAD has a subtitle track.
    bool subtitled;

    QElapsedTimer alive;

    QTimer timerTime;
    QTimer timerBeat;

protected:
    W_DECLARE_PUBLIC(WChromecast)
};

#endif // SK_NO_CHROMECAST
#endif // WCHROMECAST_P_H
