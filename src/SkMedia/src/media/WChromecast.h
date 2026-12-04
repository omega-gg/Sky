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

#ifndef WCHROMECAST_H
#define WCHROMECAST_H

// Qt includes
#include <QObject>
#include <QStringList>
#include <QImage>

// Sk includes
#include <WAbstractBackend>
#include <WChromecastScanner>

#ifndef SK_NO_CHROMECAST

class WChromecastPrivate;

//-------------------------------------------------------------------------------------------------
// WChromecast
//-------------------------------------------------------------------------------------------------

// NOTE: A source played on a Chromecast: it drives the device over Cast and a relay streams the
//       source to it. It has the FFmpeg player's interface and gives the player's events of its
//       session to its parent, so the backend handles both the same way.
class SK_MEDIA_EXPORT WChromecast : public QObject, public WPrivatable
{
    Q_OBJECT

public:
    WChromecast(const WChromecastDevice & device, QObject * parent = NULL);

public: // Interface
    void setSource(const QString     & url,
                   const QString     & audio   = QString(),
                   const QStringList & options = QStringList(), bool loop = false);

    void play(int at = 0);

    void pause();
    void stop ();

    void seek(int msec);

    void setVolume(int percent);

    void setOutput(WAbstractBackend::Output output);

    void setProxy(const QString & host, const QString & password = QString());
    void clearProxy();

    bool setQuality(int height);

    bool setTracks(int idVideo, int idAudio);

    // NOTE: The subtitle goes as a WebVTT track, a change restarts the stream at the current time.
    void setSubtitle(const QString & url);

    // NOTE: The keyframe the device shows, for a scan (see WFfmpegRelay::getFrame).
    QImage getFrame    ();
    QImage getFrameGray();

protected: // Events
    /* virtual */ bool event(QEvent * event);

private:
    W_DECLARE_PRIVATE(WChromecast)

    Q_PRIVATE_SLOT(d_func(), void onEncrypted())
    Q_PRIVATE_SLOT(d_func(), void onRead     ())

    Q_PRIVATE_SLOT(d_func(), void onReady(const QString &, int, int))

    Q_PRIVATE_SLOT(d_func(), void onTracks(const QList<WBackendTrack> &, int, int, qreal))

    Q_PRIVATE_SLOT(d_func(), void onError      ())
    Q_PRIVATE_SLOT(d_func(), void onSocketError())

    Q_PRIVATE_SLOT(d_func(), void onSubtitle())

    Q_PRIVATE_SLOT(d_func(), void onTime())
    Q_PRIVATE_SLOT(d_func(), void onBeat())
};

#include <private/WChromecast_p>

#endif // SK_NO_CHROMECAST
#endif // WCHROMECAST_H
