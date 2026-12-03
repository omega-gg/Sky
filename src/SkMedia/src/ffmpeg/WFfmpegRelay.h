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

#ifndef WFFMPEGRELAY_H
#define WFFMPEGRELAY_H

// Qt includes
#include <QObject>
#include <QStringList>
#include <QImage>

// Sk includes
#include <WAbstractBackend>

#ifndef SK_NO_FFMPEGRELAY

// Forward declarations
class QHostAddress;
class WFfmpegRelayPrivate;

//-------------------------------------------------------------------------------------------------
// WFfmpegRelay
//-------------------------------------------------------------------------------------------------

// NOTE: A source becomes a live stream over HTTP on the local network, for a device that plays
//       it: Matroska or WebM, with the streams it decodes copied and the others transcoded. An
//       image goes as it is. It knows no protocol, the caller gives its url to the device.
class SK_MEDIA_EXPORT WFfmpegRelay : public QObject, public WPrivatable
{
    Q_OBJECT

public:
    WFfmpegRelay(QObject * parent = NULL);

public: // Interface
    // NOTE: The options are VLC's, we only use the 'header=' ones.
    void setSource(const QString     & url,
                   const QString     & audio   = QString(),
                   const QStringList & options = QStringList(), bool loop = false);

    // NOTE: A new stream from this time on, 'ready' gives the time it really starts at.
    void start(int at = 0);

    void stop();

    // NOTE: These apply from the next start on.
    void setOutput(WAbstractBackend::Output output);

    void setProxy(const QString & host, const QString & password = QString());
    void clearProxy();

    bool setQuality(int height);

    bool setTracks(int idVideo, int idAudio);

    // NOTE: The FFmpeg names of the codecs the device decodes, the other streams are transcoded.
    void setCodecs(const QStringList & codecs);

    void setTranscode(bool video, bool audio);

    // NOTE: A WebVTT file served beside the stream, empty for none.
    void setSubtitle(const QByteArray & data);

    // NOTE: The urls of the current stream and its subtitle, from the address the device sees.
    QString url        (const QHostAddress & address) const;
    QString urlSubtitle(const QHostAddress & address) const;

    // NOTE: The keyframe at this time of the stream, in milliseconds from its start, decoded when
    //       we ask.
    QImage getFrame    (int time);
    QImage getFrameGray(int time);

protected: // Events
    /* virtual */ bool event(QEvent * event);

signals:
    // NOTE: The stream is served. Its duration is -1 when it's live.
    void ready(const QString & type, int start, int duration);

    void tracks(const QList<WBackendTrack> & tracks, int trackVideo, int trackAudio,
                qreal frameRate);

    void error();

private:
    W_DECLARE_PRIVATE(WFfmpegRelay)
};

#include <private/WFfmpegRelay_p>

#endif // SK_NO_FFMPEGRELAY
#endif // WFFMPEGRELAY_H
