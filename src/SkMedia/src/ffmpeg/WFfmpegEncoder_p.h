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

#ifndef WFFMPEGENCODER_P_H
#define WFFMPEGENCODER_P_H

/*  W A R N I N G
    -------------

    This file is not part of the Sk API. It exists purely as an
    implementation detail. This header file may change from version to
    version without notice, or even be removed.

    We mean it.
*/

// Qt includes
#include <QByteArray>

// Sk includes
#include <WFfmpegGraph>

// Private includes
#include <private/Sk_p>

#ifndef SK_NO_FFMPEGENCODER

// Forward declarations
struct AVCodec;
struct SwsContext;

//-------------------------------------------------------------------------------------------------
// WFfmpegEncoderPrivate
//-------------------------------------------------------------------------------------------------

class SK_MEDIA_EXPORT WFfmpegEncoderPrivate : public WPrivate
{
public:
    WFfmpegEncoderPrivate(WFfmpegEncoder * p);

    /* virtual */ ~WFfmpegEncoderPrivate();

    void init();

public: // Functions
    AVCodecContext * openContext(const AVCodec * encoder, AVBufferRef * device,
                                 int formatDevice, int width, int height);

    bool openMemory();

    int sendFrame(AVFrame * frame);

    AVFrame * applyGraph(AVFrame * frame);
    AVFrame * applyScale(AVFrame * frame);

public: // Variables
    AVCodecContext * context;

    // NOTE: The settings of the encoder, to open it again for memory frames.
    int   format;
    int   colorSpace;
    int   colorRange;
    qreal frameRate;
    int   bitRate;
    bool  header;

    // NOTE: The device of the frames, when the encoder takes them.
    AVBufferRef * device;

    // NOTE: The GPU filter resizing them, made again when their format or size changes.
    QByteArray filter;

    WFfmpegGraph graph;

    int graphFormat;
    int graphWidth;
    int graphHeight;

    SwsContext * scale;

    AVFrame * frameSoftware;
    AVFrame * frameScaled;

    // NOTE: Whether the encoder took a frame.
    bool sent;

protected:
    W_DECLARE_PUBLIC(WFfmpegEncoder)
};

#endif // SK_NO_FFMPEGENCODER
#endif // WFFMPEGENCODER_P_H
