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

#ifndef TESTPLAYERBACKEND_H
#define TESTPLAYERBACKEND_H

// Sk includes
#include <WAbstractBackend>

//-------------------------------------------------------------------------------------------------
// TestPlayerBackend
//-------------------------------------------------------------------------------------------------

// NOTE: This backend plays nothing, it stores the calls that it gets.
class TestPlayerBackend : public WAbstractBackend
{
public:
    TestPlayerBackend()
    {
        result = true;
    }

public: // Interface
    // NOTE: This returns the calls since the last time.
    QString text()
    {
        QString string = calls.join(' ');

        calls.clear();

        return string;
    }

public: // Protected functions
    using WAbstractBackend::applyFrame;

    using WAbstractBackend::stopError;

    using WAbstractBackend::applyTracks;

    using WAbstractBackend::addOutput;
    using WAbstractBackend::removeOutput;

    using WAbstractBackend::setState;
    using WAbstractBackend::setStateLoad;
    using WAbstractBackend::setVbml;
    using WAbstractBackend::setLive;
    using WAbstractBackend::setStarted;
    using WAbstractBackend::setEnded;
    using WAbstractBackend::setCurrentTime;
    using WAbstractBackend::setDuration;
    using WAbstractBackend::setProgress;
    using WAbstractBackend::setFrameRate;
    using WAbstractBackend::setOutputActive;
    using WAbstractBackend::setQualityActive;
    using WAbstractBackend::setContext;
    using WAbstractBackend::setChapters;
    using WAbstractBackend::setAmbient;
    using WAbstractBackend::setSubtitles;

    using WAbstractBackend::deleteNow;

protected: // WAbstractBackend implementation
    /* virtual */ WBackendNode * backendCreateNode() const { return NULL; }

    /* virtual */ bool backendSetSource(const QString & url, const WMediaReply *)
    {
        return call("source:" + url);
    }

    /* virtual */ bool backendPlay () { return call("play");  }
    /* virtual */ bool backendPause() { return call("pause"); }
    /* virtual */ bool backendStop () { return call("stop");  }

    /* virtual */ void backendSetVolume(qreal volume) { call("volume", volume); }

    /* virtual */ bool backendDelete() { return result; }

protected: // WAbstractBackend reimplementation
    /* virtual */ void backendSeek(int msec) { call("seek", msec); }

    /* virtual */ void backendSetSpeed(qreal speed) { call("speed", speed); }

    /* virtual */ void backendSetOutput    (Output     output)  { call("output",  output);  }
    /* virtual */ void backendSetQuality   (Quality    quality) { call("quality", quality); }
    /* virtual */ void backendSetSourceMode(SourceMode mode)    { call("mode",    mode);    }

    /* virtual */ void backendSetFillMode(FillMode fillMode) { call("fillMode", fillMode); }

    /* virtual */ void backendSetVideo(int id) { call("video", id); }
    /* virtual */ void backendSetAudio(int id) { call("audio", id); }

    /* virtual */ void backendSetScanOutput(bool enabled) { call("scan", enabled); }

    /* virtual */ void backendSetCurrentOutput(const WBackendOutput * output)
    {
        call("current:" + output->name);
    }

    /* virtual */ void backendSetAdjust(const WBackendAdjust & adjust)
    {
        call("adjust", adjust.enable);
    }

    /* virtual */ void backendSetSize(const QSizeF & size) { call("size", size.width()); }

    /* virtual */ void backendSynchronize(WBackendFrame *) { call("synchronize"); }

    /* virtual */ void backendDrawFrame(QPainter *, const QRect &) { call("draw"); }

    /* virtual */ void backendUpdateFrame() { call("update"); }
    /* virtual */ void backendNextFrame  () { call("next");   }

    /* virtual */ QImage backendGetFrame    () const { return image; }
    /* virtual */ QImage backendGetFrameGray() const { return image; }

    /* virtual */ QRectF backendRect() const { return image.rect(); }

private: // Functions
    bool call(const QString & name)
    {
        calls.append(name);

        return result;
    }

    void call(const QString & name, qreal value)
    {
        calls.append(name + ':' + QString::number(value));
    }

public: // Variables
    QStringList calls;

    // NOTE: What we return to play, pause, stop and delete.
    bool result;

    QImage image;
};

#endif // TESTPLAYERBACKEND_H
